#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "netwatch6/application.hpp"
#include "netwatch6/config_loader.hpp"
#include "netwatch6/csv.hpp"
#include "netwatch6/dashboard.hpp"
#include "netwatch6/ipv6.hpp"
#include "netwatch6/measurement_store.hpp"
#include "netwatch6/network_probe.hpp"
#include "netwatch6/types.hpp"

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Callable> void expectThrows(Callable&& callable, const std::string& message) {
    try {
        callable();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error(message);
}

void writeText(const std::filesystem::path& path, const std::string& content) {
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path());
    }
    std::ofstream output(path, std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Testdatei kann nicht erstellt werden: " + path.string());
    }
    output << content;
}

std::string readText(const std::filesystem::path& path) {
    std::ifstream input(path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

class CountingProbe final : public netwatch6::INetworkProbe {
  public:
    netwatch6::ProbeResult probe(const netwatch6::Device&, std::chrono::milliseconds) override {
        const int nowActive = active.fetch_add(1) + 1;
        int observedPeak = peak.load();
        while (nowActive > observedPeak && !peak.compare_exchange_weak(observedPeak, nowActive)) {
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
        active.fetch_sub(1);
        return {true, 42.0, netwatch6::ProbeError::None, "Fake-Antwort"};
    }

    std::atomic<int> active{0};
    std::atomic<int> peak{0};
};

class UnavailableProbe final : public netwatch6::INetworkProbe {
  public:
    netwatch6::ProbeResult probe(const netwatch6::Device&, std::chrono::milliseconds) override {
        return {false, std::nullopt, netwatch6::ProbeError::ToolMissing, "Ping-Werkzeug fehlt"};
    }
};

class MemoryStore final : public netwatch6::IMeasurementStore {
  public:
    void append(const std::vector<netwatch6::Measurement>& measurements) override {
        items.insert(items.end(), measurements.begin(), measurements.end());
    }

    std::vector<netwatch6::Measurement> readAll() const override {
        return items;
    }

    netwatch6::AvailabilityByDevice readAvailability() const override {
        netwatch6::AvailabilityByDevice result;
        for (const auto& item : items) {
            if (item.status == netwatch6::HealthStatus::Unknown) {
                continue;
            }
            auto& summary = result[item.device.name];
            ++summary.known;
            if (item.status != netwatch6::HealthStatus::Offline) {
                ++summary.reachable;
            }
        }
        return result;
    }

    std::vector<netwatch6::Measurement> items;
};

} // namespace

int main() {
    using namespace netwatch6;
    const auto unique = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto temporary = std::filesystem::temp_directory_path() / ("netwatch6-tests-" + unique);
    std::filesystem::create_directories(temporary);

    std::vector<std::pair<std::string, std::function<void()>>> tests{
        {"IPv6-Validierung akzeptiert echte Literale und blockiert Injektion",
         [] {
             expect(isValidIpv6Address("::1"), "Loopback muss gueltig sein");
             expect(isValidIpv6Address("2001:db8:10::42"), "GUA muss gueltig sein");
             expect(isValidIpv6Address("fe80::1%Ethernet-2"), "Scope muss gueltig sein");
             expect(!isValidIpv6Address("192.0.2.1"), "IPv4 darf nicht gelten");
             expect(!isValidIpv6Address("2001:db8::1 & calc"), "Shellzeichen muessen scheitern");
             expect(!isValidIpv6Address("2001:db8:::1"), "Dreifach-Doppelpunkt muss scheitern");
         }},
        {"CSV-Parser verarbeitet Kommas und Anfuehrungszeichen",
         [] {
             const auto row = parseCsvRow("alpha,\"Berlin, Mitte\",\"a\"\"b\"");
             expect(row.size() == 3, "Drei CSV-Felder erwartet");
             expect(row[1] == "Berlin, Mitte", "Komma im Feld ging verloren");
             expect(row[2] == "a\"b", "Escaped Quote ging verloren");
             expect(parseCsvRow(encodeCsvField("x,y\"z"))[0] == "x,y\"z",
                    "CSV-Roundtrip fehlgeschlagen");
         }},
        {"Geraetekonfiguration wird validiert",
         [&temporary] {
             const auto valid = temporary / "devices-valid.csv";
             writeText(valid, "name,ipv6,location,role,enabled\n"
                              "Router-HH,2001:db8:10::1,Hamburg,Router,true\n"
                              "Server-B,2001:db8:30::10,Berlin,Server,false\n");
             const auto devices = ConfigLoader::loadDevices(valid);
             expect(devices.size() == 2, "Zwei Geraete erwartet");
             expect(!devices[1].enabled, "false wurde nicht gelesen");

             const auto duplicate = temporary / "devices-duplicate.csv";
             writeText(duplicate, "name,ipv6,location,role,enabled\n"
                                  "A,2001:db8::1,X,Router,true\n"
                                  "a,2001:db8::2,Y,Router,true\n");
             expectThrows([&] { ConfigLoader::loadDevices(duplicate); },
                          "Doppelte Namen muessen abgewiesen werden");
         }},
        {"Metriken sind die zweite Datenquelle und bleiben im Wertebereich",
         [&temporary] {
             const auto valid = temporary / "metrics-valid.csv";
             writeText(valid, "device,cpu_percent,memory_percent,disk_percent\n"
                              "Server-B,25.5,64,80\n");
             const auto metrics = ConfigLoader::loadServerMetrics(valid, false);
             expect(metrics.size() == 1, "Eine Metrikzeile erwartet");
             expect(metrics.at("server-b").cpuPercent == 25.5, "CPU falsch gelesen");

             const auto invalid = temporary / "metrics-invalid.csv";
             writeText(invalid, "device,cpu_percent,memory_percent,disk_percent\n"
                                "Server-B,101,64,80\n");
             expectThrows([&] { ConfigLoader::loadServerMetrics(invalid, false); },
                          "CPU ueber 100 muss abgewiesen werden");

             const auto notFinite = temporary / "metrics-nan.csv";
             writeText(notFinite, "device,cpu_percent,memory_percent,disk_percent\n"
                                  "Server-B,nan,64,80\n");
             expectThrows([&] { ConfigLoader::loadServerMetrics(notFinite, false); },
                          "NaN muss abgewiesen werden");

             const auto duplicate = temporary / "metrics-duplicate.csv";
             writeText(duplicate, "device,cpu_percent,memory_percent,disk_percent\n"
                                  "Server-B,10,20,30\n"
                                  "server-b,11,21,31\n");
             expectThrows([&] { ConfigLoader::loadServerMetrics(duplicate, false); },
                          "Doppelte Metriknamen muessen abgewiesen werden");
         }},
        {"Lokalisierte Ping-Latenzen werden gelesen",
         [] {
             const auto english = SystemPingProbe::parseLatency("time=12.7 ms");
             const auto german = SystemPingProbe::parseLatency("Zeit=12,7ms");
             const auto belowOne = SystemPingProbe::parseLatency("time<1ms");
             expect(english && *english == 12.7, "Englische Latenz falsch");
             expect(german && *german == 12.7, "Deutsche Latenz falsch");
             expect(belowOne && *belowOne == 0.5, "Kleiner-als-Latenz falsch");
         }},
        {"Statusregeln unterscheiden Netz- und Infrastrukturfehler",
         [] {
             ProbeResult online{true, 20.0, ProbeError::None, "ok"};
             ProbeResult slow{true, 160.0, ProbeError::None, "slow"};
             ProbeResult offline{false, std::nullopt, ProbeError::Timeout, "timeout"};
             ProbeResult missing{false, std::nullopt, ProbeError::ToolMissing, "missing"};
             expect(evaluateHealth(online, std::nullopt) == HealthStatus::Healthy,
                    "Online muss gesund sein");
             expect(evaluateHealth(slow, std::nullopt) == HealthStatus::Warning,
                    "Langsam muss Warnung sein");
             expect(evaluateHealth(offline, std::nullopt) == HealthStatus::Offline,
                    "Timeout muss offline sein");
             expect(evaluateHealth(missing, std::nullopt) == HealthStatus::Unknown,
                    "Fehlendes Tool darf nicht offline ergeben");
             expect(evaluateHealth(online, ServerMetrics{96, 10, 10}) == HealthStatus::Critical,
                    "Kritische CPU muss kritisch sein");
         }},
        {"Simulation ist reproduzierbar",
         [] {
             SimulationProbe probe;
             Device device{"Server-B", "2001:db8:30:10::10", "Berlin", "Server", true};
             const auto first = probe.probe(device, std::chrono::milliseconds(1));
             const auto second = probe.probe(device, std::chrono::milliseconds(9999));
             expect(first.reachable == second.reachable, "Erreichbarkeit nicht reproduzierbar");
             expect(first.latencyMs == second.latencyMs, "Latenz nicht reproduzierbar");
         }},
        {"CSV-Speicher schreibt Header einmal und liest verlustfrei",
         [&temporary] {
             const auto path = temporary / "measurements.csv";
             CsvMeasurementStore store(path);
             Measurement measurement;
             measurement.timestamp = parseTimestamp("2026-09-25T10:00:00Z");
             measurement.device = {"Server, B", "2001:db8:30::10", "Berlin", "Server", true};
             measurement.probe = {true, 0.0004, ProbeError::None, "Antwort,\nok"};
             measurement.metrics = ServerMetrics{20, 30, 40};
             measurement.status = HealthStatus::Healthy;
             store.append({measurement});
             store.append({measurement});
             const auto loaded = store.readAll();
             expect(loaded.size() == 2, "Zwei Messungen erwartet");
             expect(loaded[0].device.name == "Server, B", "CSV-Name ging verloren");
             expect(loaded[0].probe.latencyMs == measurement.probe.latencyMs,
                    "CSV-Latenz wurde verlustbehaftet gerundet");
             expect(loaded[0].probe.detail == "Antwort, ok",
                    "Zeilenumbruch im Detail wurde nicht sicher normalisiert");
             const auto availability = store.readAvailability();
             expect(availability.at("Server, B").known == 2 &&
                        availability.at("Server, B").reachable == 2,
                    "Verfuegbarkeitsaggregation ist falsch");
             const std::string raw = readText(path);
             const auto firstHeader = raw.find("timestamp_utc");
             expect(firstHeader != std::string::npos &&
                        raw.find("timestamp_utc", firstHeader + 1) == std::string::npos,
                    "Header wurde mehrfach geschrieben");

             const auto incompatible = temporary / "measurements-foreign.csv";
             writeText(incompatible, "other,columns\nvalue,data\n");
             CsvMeasurementStore incompatibleStore(incompatible);
             expectThrows([&] { incompatibleStore.append({measurement}); },
                          "Fremdes CSV-Schema darf nicht erweitert werden");

             const auto atomicPath = temporary / "measurements-atomic.csv";
             CsvMeasurementStore atomicStore(atomicPath);
             Measurement invalid = measurement;
             invalid.metrics->cpuPercent = std::numeric_limits<double>::quiet_NaN();
             expectThrows([&] { atomicStore.append({measurement, invalid}); },
                          "Ungueltiger Batch muss vor dem ersten Schreibzugriff scheitern");
             expect(!std::filesystem::exists(atomicPath),
                    "Ungueltiger Batch darf keine Teildatei erzeugen");

             const auto partialMetrics = temporary / "measurements-partial.csv";
             writeText(partialMetrics,
                       "timestamp_utc,name,ipv6,location,role,status,reachable,latency_ms,"
                       "probe_error,cpu_percent,memory_percent,disk_percent,detail\n"
                       "2026-09-25T10:00:00Z,A,::1,X,Test,HEALTHY,true,1,NONE,10,,,ok\n");
             CsvMeasurementStore partialStore(partialMetrics);
             expectThrows([&] { partialStore.readAll(); },
                          "Teilweise vorhandene Servermetriken muessen scheitern");
         }},
        {"Dashboard escaped nicht vertrauenswuerdige Texte",
         [&temporary] {
             Measurement measurement;
             measurement.timestamp = parseTimestamp("2026-09-25T10:00:00Z");
             measurement.device = {"<script>alert(1)</script>", "::1", "X & Y", "Test", true};
             measurement.probe = {true, 1.0, ProbeError::None, "\"ok\" & <gut>"};
             measurement.status = HealthStatus::Healthy;
             const auto output = temporary / "dashboard.html";
             DashboardGenerator::write(output, {measurement},
                                       {{measurement.device.name, AvailabilitySummary{1, 1}}});
             const std::string html = readText(output);
             expect(html.find("<script>alert(1)</script>") == std::string::npos,
                    "HTML-Injection wurde nicht escaped");
             expect(html.find("&lt;script&gt;") != std::string::npos, "Escaped Text fehlt");
         }},
        {"Kompletter Anwendungszyklus kombiniert beide Datenquellen",
         [&temporary] {
             const auto devices = temporary / "integration-devices.csv";
             const auto metrics = temporary / "integration-metrics.csv";
             writeText(devices, "name,ipv6,location,role,enabled\n"
                                "Server-B,2001:db8:30::10,Berlin,Server,true\n"
                                "Router-HH,2001:db8:10::1,Hamburg,Router,true\n"
                                "Router-HL,2001:db8:20::1,Luebeck,Router,true\n");
             writeText(metrics, "device,cpu_percent,memory_percent,disk_percent\n"
                                "Server-B,10,20,30\n");
             ApplicationOptions options;
             options.devicesPath = devices;
             options.metricsPath = metrics;
             options.dashboardPath = temporary / "integration-dashboard.html";
             options.statusJsonPath = temporary / "integration-status.json";
             options.logPath = temporary / "integration.log";
             options.iterations = 1;
             options.maxParallel = 2;
             auto memory = std::make_unique<MemoryStore>();
             MemoryStore* memoryView = memory.get();
             auto countingProbe = std::make_unique<CountingProbe>();
             CountingProbe* probeView = countingProbe.get();
             Application application(options, std::move(countingProbe), std::move(memory));
             expect(application.run() == 0, "Anwendungslauf fehlgeschlagen");
             expect(memoryView->items.size() == 3, "Messungen wurden nicht gespeichert");
             expect(memoryView->items[0].metrics.has_value(), "Metriken wurden nicht verknuepft");
             expect(probeView->peak.load() <= 2,
                    "Konfigurierte Parallelitaetsgrenze wurde ueberschritten");
             expect(std::filesystem::exists(options.dashboardPath), "Dashboard fehlt");
             const std::string json = readText(*options.statusJsonPath);
             expect(json.find("\"name\":\"Server-B\"") != std::string::npos &&
                        json.find("\"cpu_percent\":10") != std::string::npos &&
                        json.find("\"simulated\":false") != std::string::npos,
                    "JSON-Ausgabe enthaelt nicht den erwarteten Messzyklus");

             ApplicationOptions unavailableOptions = options;
             unavailableOptions.dashboardEnabled = false;
             unavailableOptions.logPath = temporary / "unavailable.log";
             Application unavailable(unavailableOptions, std::make_unique<UnavailableProbe>(),
                                     std::make_unique<MemoryStore>());
             expect(unavailable.run() == 4,
                    "Kompletter Probe-Infrastrukturausfall braucht Exitcode 4");
         }},
        {"UTC-Zeitstempel hat einen stabilen Roundtrip", [] {
             const std::string value = "2026-09-25T12:34:56Z";
             expect(formatTimestamp(parseTimestamp(value)) == value,
                    "Zeitstempel-Roundtrip fehlgeschlagen");
             expectThrows([] { parseTimestamp("2026-02-30T12:00:00Z"); },
                          "Nicht existierendes Datum muss scheitern");
             expectThrows([] { parseTimestamp("2026-09-25T12:34:56Zrest"); },
                          "Suffix nach Zeitstempel muss scheitern");
         }}};

#if NETWATCH6_HAS_SQLITE
    tests.push_back(
        {"SQLite speichert und aggregiert Messungen", [&temporary] {
             auto store =
                 makeMeasurementStore(StorageBackend::Sqlite, temporary / "measurements.sqlite");
             Measurement measurement;
             measurement.timestamp = parseTimestamp("2026-09-25T11:00:00Z");
             measurement.device = {"SQLite-Server", "2001:db8::50", "Test", "Server", true};
             measurement.probe = {true, 8.0, ProbeError::None, "SQLite-Test"};
             measurement.metrics = ServerMetrics{10, 20, 30};
             measurement.status = HealthStatus::Healthy;
             store->append({measurement});
             const auto loaded = store->readAll();
             expect(loaded.size() == 1, "SQLite-Messung fehlt");
             expect(loaded[0].device.name == "SQLite-Server", "SQLite-Roundtrip ist falsch");
             const auto availability = store->readAvailability();
             expect(availability.at("SQLite-Server").known == 1 &&
                        availability.at("SQLite-Server").reachable == 1,
                    "SQLite-Aggregation ist falsch");
         }});
#endif

    std::size_t passed = 0;
    for (const auto& test : tests) {
        try {
            test.second();
            ++passed;
            std::cout << "[OK]   " << test.first << '\n';
        } catch (const std::exception& exception) {
            std::cerr << "[FAIL] " << test.first << ": " << exception.what() << '\n';
        } catch (...) {
            std::cerr << "[FAIL] " << test.first << ": unbekannter Fehler\n";
        }
    }

    std::error_code cleanupError;
    std::filesystem::remove_all(temporary, cleanupError);
    std::cout << passed << "/" << tests.size() << " Tests erfolgreich\n";
    return passed == tests.size() ? 0 : 1;
}
