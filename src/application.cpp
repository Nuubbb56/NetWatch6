#include "netwatch6/application.hpp"

#include <algorithm>
#include <csignal>
#include <cstdio>
#include <future>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "netwatch6/config_loader.hpp"
#include "netwatch6/csv.hpp"
#include "netwatch6/dashboard.hpp"
#include "netwatch6/logger.hpp"
#include "netwatch6/status_json.hpp"

#ifdef NETWATCH6_WITH_PI
#include "netwatch6/pi_metrics.hpp"
#endif

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace netwatch6 {
namespace {

volatile std::sig_atomic_t stopRequested = 0;

void signalHandler(int /*signal*/) {
    stopRequested = 1;
}

std::filesystem::path normalizedAbsolute(const std::filesystem::path& path) {
    std::error_code error;
    auto absolute = std::filesystem::absolute(path, error);
    return (error ? path : absolute).lexically_normal();
}

bool samePath(const std::filesystem::path& left, const std::filesystem::path& right) {
    std::error_code leftExistsError;
    std::error_code rightExistsError;
    const bool leftExists = std::filesystem::exists(left, leftExistsError);
    const bool rightExists = std::filesystem::exists(right, rightExistsError);
    if (!leftExistsError && !rightExistsError && leftExists && rightExists) {
        std::error_code equivalentError;
        const bool equivalent = std::filesystem::equivalent(left, right, equivalentError);
        if (!equivalentError) {
            return equivalent;
        }
    }

    std::error_code leftCanonicalError;
    std::error_code rightCanonicalError;
    auto normalizedLeft =
        std::filesystem::weakly_canonical(normalizedAbsolute(left), leftCanonicalError);
    auto normalizedRight =
        std::filesystem::weakly_canonical(normalizedAbsolute(right), rightCanonicalError);
    if (leftCanonicalError) {
        normalizedLeft = normalizedAbsolute(left);
    }
    if (rightCanonicalError) {
        normalizedRight = normalizedAbsolute(right);
    }
#ifdef _WIN32
    const std::wstring leftText = normalizedLeft.native();
    const std::wstring rightText = normalizedRight.native();
    return CompareStringOrdinal(leftText.c_str(), -1, rightText.c_str(), -1, TRUE) == CSTR_EQUAL;
#else
    return normalizedLeft == normalizedRight;
#endif
}

} // namespace

void validateApplicationOptions(const ApplicationOptions& options) {
    if (options.piExporterPort) {
        if (*options.piExporterPort == 0 || *options.piExporterPort > 65535) {
            throw std::invalid_argument("Node-Exporter-Port muss zwischen 1 und 65535 liegen");
        }
        if (options.simulationMode || options.metricsFileRequired) {
            throw std::invalid_argument(
                "--pi kann nicht mit --simulate oder --metrics kombiniert werden");
        }
#ifndef NETWATCH6_WITH_PI
        throw std::invalid_argument(
            "Pi-Modus fehlt in diesem Build. Mit NETWATCH6_WITH_PI=ON bauen.");
#endif
    }
    if (options.timeout.count() <= 0) {
        throw std::invalid_argument("Das Ping-Zeitlimit muss groesser als null sein");
    }
    if (options.timeout > std::chrono::seconds(60)) {
        throw std::invalid_argument("Das Ping-Zeitlimit darf hoechstens 60000 ms betragen");
    }
    if (options.interval.count() < 0) {
        throw std::invalid_argument("Das Intervall darf nicht negativ sein");
    }
    if (options.iterations == 0 && options.interval.count() == 0) {
        throw std::invalid_argument("Dauerbetrieb erfordert ein positives Intervall");
    }
    if (options.iterations > 1 && options.interval.count() == 0) {
        throw std::invalid_argument("Mehrere Zyklen erfordern ein positives Intervall");
    }
    if (options.maxParallel == 0) {
        throw std::invalid_argument("Die Parallelitaetsgrenze muss groesser als null sein");
    }
    if (options.maxParallel > 128) {
        throw std::invalid_argument("Die Parallelitaetsgrenze darf hoechstens 128 betragen");
    }

    std::vector<std::pair<std::string, std::filesystem::path>> paths{
        {"Geraetedatei", options.devicesPath},
        {"Metrikdatei", options.metricsPath},
        {"Messspeicher", options.storagePath},
        {"Logdatei", options.logPath}};
    if (options.dashboardEnabled) {
        paths.emplace_back("Dashboard", options.dashboardPath);
    }
    if (options.statusJsonPath) {
        paths.emplace_back("JSON-Status", *options.statusJsonPath);
    }
    for (const auto& item : paths) {
        if (item.second.empty()) {
            throw std::invalid_argument(item.first + " darf keinen leeren Pfad verwenden");
        }
    }
    for (std::size_t left = 0; left < paths.size(); ++left) {
        for (std::size_t right = left + 1; right < paths.size(); ++right) {
            if (samePath(paths[left].second, paths[right].second)) {
                throw std::invalid_argument(
                    paths[left].first + " und " + paths[right].first +
                    " duerfen nicht dieselbe Datei verwenden: " + paths[left].second.string());
            }
        }
    }
}

Application::Application(ApplicationOptions options) : options_(std::move(options)) {
    validateApplicationOptions(options_);
    probe_ = makeNetworkProbe(options_.simulationMode);
    store_ = makeMeasurementStore(options_.storageBackend, options_.storagePath);
}

Application::Application(ApplicationOptions options, std::unique_ptr<INetworkProbe> probe,
                         std::unique_ptr<IMeasurementStore> store)
    : options_(std::move(options)), probe_(std::move(probe)), store_(std::move(store)) {
    validateApplicationOptions(options_);
    if (!probe_ || !store_) {
        throw std::invalid_argument("Probe und Speicher duerfen nicht leer sein");
    }
}

int Application::run() {
    stopRequested = 0;
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    Logger logger(options_.logPath);
    const char* mode = options_.piExporterPort
                           ? "Raspberry Pi / Node Exporter"
                           : (options_.simulationMode ? "Simulation" : "realer IPv6-Ping");
    logger.info(std::string("NetWatch6 gestartet (") + mode + ")");

    try {
        unsigned int completed = 0;
        unsigned int operationalCycles = 0;
        while (stopRequested == 0 &&
               (options_.iterations == 0 || completed < options_.iterations)) {
            const IterationResult result = runIteration();
            if (result == IterationResult::Stopped) {
                logger.warning("Monitoring-Zyklus wegen Stoppsignal abgebrochen");
                break;
            }
            ++completed;
            if (result == IterationResult::InfrastructureUnavailable) {
                logger.error("Monitoring-Zyklus " + std::to_string(completed) +
                             " ohne ausfuehrbare Probe-Infrastruktur abgeschlossen");
            } else {
                ++operationalCycles;
                logger.info("Monitoring-Zyklus " + std::to_string(completed) + " abgeschlossen");
            }

            if (options_.interval.count() <= 0 ||
                (options_.iterations != 0 && completed >= options_.iterations)) {
                break;
            }
            const auto nextRun = std::chrono::steady_clock::now() + options_.interval;
            while (stopRequested == 0 && std::chrono::steady_clock::now() < nextRun) {
                const auto remaining = nextRun - std::chrono::steady_clock::now();
                std::this_thread::sleep_for(
                    std::min(std::chrono::duration_cast<std::chrono::milliseconds>(remaining),
                             std::chrono::milliseconds(200)));
            }
        }

        logger.info("NetWatch6 beendet");
        return completed > 0 && operationalCycles == 0 ? 4 : 0;
    } catch (const std::exception& exception) {
        try {
            logger.error(std::string("NetWatch6 wird wegen eines Laufzeitfehlers beendet: ") +
                         exception.what());
        } catch (...) {
            std::fputs("NetWatch6: zusaetzliche Fehlerprotokollierung fehlgeschlagen\n", stderr);
        }
        throw;
    }
}

Application::IterationResult Application::runIteration() {
    std::vector<Device> devices = ConfigLoader::loadDevices(options_.devicesPath);
    std::unordered_set<std::string> configuredDeviceNames;
    for (const auto& device : devices) {
        configuredDeviceNames.insert(lowercase(device.name));
    }
    const auto metricsByDevice =
        options_.piExporterPort
            ? std::unordered_map<std::string, ServerMetrics>{}
            : ConfigLoader::loadServerMetrics(options_.metricsPath, !options_.metricsFileRequired);
    for (const auto& entry : metricsByDevice) {
        if (configuredDeviceNames.find(entry.first) == configuredDeviceNames.end()) {
            throw std::runtime_error("Metrikdatei verweist auf ein unbekanntes Geraet: " +
                                     entry.first);
        }
    }
    devices.erase(std::remove_if(devices.begin(), devices.end(),
                                 [](const Device& device) { return !device.enabled; }),
                  devices.end());
    if (devices.empty()) {
        throw std::runtime_error("Es ist kein aktives Geraet konfiguriert");
    }

    const auto timestamp = std::chrono::system_clock::now();
    std::vector<Measurement> latest;
    latest.reserve(devices.size());
    const std::size_t batchSize = std::max<std::size_t>(1, options_.maxParallel);
    for (std::size_t offset = 0; offset < devices.size(); offset += batchSize) {
        if (stopRequested != 0) {
            break;
        }
        const std::size_t end = std::min(devices.size(), offset + batchSize);
        std::vector<std::future<Measurement>> futures;
        futures.reserve(end - offset);
        for (std::size_t index = offset; index < end; ++index) {
            const Device device = devices[index];
            futures.push_back(
                std::async(std::launch::async, [this, device, timestamp, &metricsByDevice]() {
                    Measurement measurement;
                    measurement.timestamp = timestamp;
                    measurement.device = device;
                    const auto metrics = metricsByDevice.find(lowercase(device.name));
                    if (metrics != metricsByDevice.end()) {
                        measurement.metrics = metrics->second;
                    }
                    try {
#ifdef NETWATCH6_WITH_PI
                        if (options_.piExporterPort) {
                            auto result =
                                readPiExporter(device, *options_.piExporterPort, options_.timeout);
                            measurement.probe = std::move(result.probe);
                            measurement.metrics = result.metrics;
                        } else
#endif
                        {
                            measurement.probe = probe_->probe(device, options_.timeout);
                        }
                    } catch (const std::exception& exception) {
                        measurement.probe = {false, std::nullopt, ProbeError::InternalError,
                                             std::string("Probe-Fehler: ") + exception.what()};
                    } catch (...) {
                        measurement.probe = {false, std::nullopt, ProbeError::InternalError,
                                             "Unbekannter Probe-Fehler"};
                    }
                    measurement.status = evaluateHealth(measurement.probe, measurement.metrics);
                    return measurement;
                }));
        }
        for (auto& future : futures) {
            latest.push_back(future.get());
        }
    }

    const bool complete = latest.size() == devices.size();
    if (latest.empty() && !complete) {
        return IterationResult::Stopped;
    }
    store_->append(latest);
    if (complete && options_.dashboardEnabled) {
        DashboardGenerator::write(options_.dashboardPath, latest, store_->readAvailability());
    }
    if (complete && options_.statusJsonPath) {
        writeStatusJson(*options_.statusJsonPath, latest, options_.simulationMode);
    }
    if (!complete) {
        return IterationResult::Stopped;
    }
    const bool infrastructureUnavailable =
        std::all_of(latest.begin(), latest.end(), [](const Measurement& measurement) {
            return measurement.probe.error == ProbeError::ToolMissing ||
                   measurement.probe.error == ProbeError::InternalError;
        });
    return infrastructureUnavailable ? IterationResult::InfrastructureUnavailable
                                     : IterationResult::Completed;
}

} // namespace netwatch6
