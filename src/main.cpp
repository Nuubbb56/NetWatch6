#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "netwatch6/application.hpp"
#include "netwatch6/measurement_store.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

namespace {

void printUsage() {
    std::cout << "NetWatch6 " << NETWATCH6_VERSION << " – IPv6-Netzwerkmonitoring in C++\n\n"
              << "Aufruf:\n"
              << "  netwatch6 [Optionen]\n\n"
              << "Optionen:\n"
              << "  --devices DATEI       Geraeteliste (Standard: config/devices.csv)\n"
              << "  --metrics DATEI       Servermetriken als zweite Datenquelle\n"
              << "  --pi                  Live-Metriken vom Node Exporter auf Raspberry Pis\n"
              << "  --pi-port N           Node-Exporter-Port fuer --pi (Standard: 9100)\n"
              << "  --csv DATEI           Messungen in CSV speichern (Standard)\n"
              << "  --sqlite DATEI        Messungen in SQLite speichern, falls eingebaut\n"
              << "  --dashboard DATEI     Statisches HTML-Dashboard schreiben\n"
              << "  --no-dashboard        Dashboard-Erzeugung deaktivieren\n"
              << "  --status-json DATEI   Letzten Messzyklus als JSON ausgeben\n"
              << "  --log DATEI           Logdatei festlegen\n"
              << "  --timeout-ms N        Zeitlimit je Anfrage 1..60000 ms (Standard: 1500)\n"
              << "  --once                Genau einen Zyklus ausfuehren (Standard)\n"
              << "  --interval N          Alle N Sekunden pruefen; ohne --iterations dauerhaft\n"
              << "  --iterations N        Anzahl Zyklen; 0 bedeutet dauerhaft\n"
              << "  --jobs N              Maximale parallele Pruefungen 1..128 (Standard: 8)\n"
              << "  --simulate            Reproduzierbare Messwerte ohne echtes Netzwerk\n"
              << "  --version             Versions- und Featureinformationen\n"
              << "  --help                 Diese Hilfe anzeigen\n";
}

std::filesystem::path executablePath() {
#ifdef _WIN32
    std::wstring buffer(32768, L'\0');
    const DWORD length =
        GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size()) {
        return {};
    }
    buffer.resize(length);
    return std::filesystem::path(buffer);
#elif defined(__APPLE__)
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buffer(size);
    if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
        return {};
    }
    return std::filesystem::path(buffer.data());
#else
    std::array<char, 4096> buffer{};
    const ssize_t length = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
    if (length <= 0) {
        return {};
    }
    return std::filesystem::path(std::string(buffer.data(), static_cast<std::size_t>(length)));
#endif
}

void resolveInstalledConfig(std::filesystem::path& configuredPath,
                            const std::filesystem::path& defaultRelativePath) {
    if (configuredPath != defaultRelativePath || std::filesystem::exists(configuredPath)) {
        return;
    }
    const auto executable = executablePath();
    if (executable.empty()) {
        return;
    }
    const auto candidate =
        (executable.parent_path() / ".." / "share" / "netwatch6" / defaultRelativePath)
            .lexically_normal();
    if (std::filesystem::exists(candidate)) {
        configuredPath = candidate;
    }
}

unsigned int parseUnsigned(const std::string& value, const std::string& option, bool allowZero) {
    if (value.empty() || value.front() == '-') {
        throw std::invalid_argument(option + " erwartet eine nichtnegative Ganzzahl");
    }
    std::size_t consumed = 0;
    unsigned long parsed = 0;
    try {
        parsed = std::stoul(value, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument(option + " erwartet eine Ganzzahl, erhalten: " + value);
    }
    if (consumed != value.size() || parsed > std::numeric_limits<unsigned int>::max() ||
        (!allowZero && parsed == 0)) {
        throw std::invalid_argument("Ungueltiger Wert fuer " + option + ": " + value);
    }
    return static_cast<unsigned int>(parsed);
}

std::string nextValue(int& index, int argc, char* argv[], const std::string& option) {
    if (index + 1 >= argc) {
        throw std::invalid_argument("Wert fehlt nach " + option);
    }
    return argv[++index];
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        netwatch6::ApplicationOptions options;
        bool intervalSpecified = false;
        bool iterationsSpecified = false;
        bool onceSpecified = false;
        bool devicesSpecified = false;
        bool metricsSpecified = false;
        bool piMode = false;
        std::optional<unsigned int> exporterPort;
        bool storageSpecified = false;
        bool dashboardSpecified = false;
        bool logSpecified = false;

        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--help" || argument == "-h") {
                printUsage();
                return 0;
            }
            if (argument == "--version") {
                std::cout << "NetWatch6 " << NETWATCH6_VERSION
                          << "\nSQLite: " << (netwatch6::sqliteSupportAvailable() ? "ja" : "nein")
#ifdef NETWATCH6_WITH_PI
                          << "\nRaspberry Pi: ja"
#else
                          << "\nRaspberry Pi: nein"
#endif
                          << '\n';
                return 0;
            }
            if (argument == "--devices") {
                options.devicesPath = nextValue(index, argc, argv, argument);
                devicesSpecified = true;
            } else if (argument == "--metrics") {
                options.metricsPath = nextValue(index, argc, argv, argument);
                options.metricsFileRequired = true;
                metricsSpecified = true;
            } else if (argument == "--pi") {
                piMode = true;
            } else if (argument == "--pi-port") {
                exporterPort =
                    parseUnsigned(nextValue(index, argc, argv, argument), argument, false);
            } else if (argument == "--csv") {
                options.storageBackend = netwatch6::StorageBackend::Csv;
                options.storagePath = nextValue(index, argc, argv, argument);
                storageSpecified = true;
            } else if (argument == "--sqlite") {
                options.storageBackend = netwatch6::StorageBackend::Sqlite;
                options.storagePath = nextValue(index, argc, argv, argument);
                storageSpecified = true;
            } else if (argument == "--dashboard") {
                options.dashboardPath = nextValue(index, argc, argv, argument);
                options.dashboardEnabled = true;
                dashboardSpecified = true;
            } else if (argument == "--no-dashboard") {
                options.dashboardEnabled = false;
            } else if (argument == "--status-json") {
                options.statusJsonPath = nextValue(index, argc, argv, argument);
            } else if (argument == "--log") {
                options.logPath = nextValue(index, argc, argv, argument);
                logSpecified = true;
            } else if (argument == "--timeout-ms") {
                options.timeout = std::chrono::milliseconds(
                    parseUnsigned(nextValue(index, argc, argv, argument), argument, false));
            } else if (argument == "--interval") {
                options.interval = std::chrono::seconds(
                    parseUnsigned(nextValue(index, argc, argv, argument), argument, false));
                intervalSpecified = true;
            } else if (argument == "--iterations") {
                options.iterations =
                    parseUnsigned(nextValue(index, argc, argv, argument), argument, true);
                iterationsSpecified = true;
            } else if (argument == "--jobs") {
                options.maxParallel =
                    parseUnsigned(nextValue(index, argc, argv, argument), argument, false);
            } else if (argument == "--once") {
                onceSpecified = true;
            } else if (argument == "--simulate") {
                options.simulationMode = true;
            } else {
                throw std::invalid_argument("Unbekannte Option: " + argument);
            }
        }

        if (onceSpecified && (intervalSpecified || iterationsSpecified)) {
            throw std::invalid_argument(
                "--once kann nicht mit --interval oder --iterations kombiniert werden");
        }
        if (onceSpecified) {
            options.interval = std::chrono::seconds(0);
            options.iterations = 1;
        } else if (intervalSpecified && !iterationsSpecified) {
            options.iterations = 0;
        }
        if (!intervalSpecified && iterationsSpecified && options.iterations != 1) {
            throw std::invalid_argument(
                "--iterations mit einem Wert ungleich 1 erfordert --interval");
        }
        if (options.iterations == 0 && options.interval.count() == 0) {
            throw std::invalid_argument("Dauerbetrieb (--iterations 0) erfordert --interval");
        }

        if (exporterPort && !piMode) {
            throw std::invalid_argument("--pi-port erfordert --pi");
        }
        if (piMode) {
            if (!devicesSpecified) {
                throw std::invalid_argument(
                    "--pi erfordert eine eigene Geraeteliste mit --devices");
            }
            options.piExporterPort = exporterPort.value_or(9100);
            if (!storageSpecified) {
                options.storagePath = "data/pi-measurements.csv";
            }
            if (!dashboardSpecified) {
                options.dashboardPath = "dashboard/pi.html";
            }
            if (!logSpecified) {
                options.logPath = "logs/netwatch6-pi.log";
            }
            if (!options.statusJsonPath) {
                options.statusJsonPath = "data/pi-status.json";
            }
        }

        if (!devicesSpecified) {
            resolveInstalledConfig(options.devicesPath, "config/devices.csv");
        }
        if (!metricsSpecified) {
            resolveInstalledConfig(options.metricsPath, "config/server_metrics.csv");
        }

        netwatch6::Application application(std::move(options));
        return application.run();
    } catch (const std::invalid_argument& exception) {
        std::cerr << "Konfigurationsfehler: " << exception.what() << "\n\n";
        printUsage();
        return 2;
    } catch (const std::exception& exception) {
        std::cerr << "NetWatch6 konnte nicht ausgefuehrt werden: " << exception.what() << '\n';
        return 3;
    }
}
