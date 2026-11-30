# NetWatch6 – Ist-Architektur und UML

## 1. Geltungsbereich

Dieses Dokument bildet den vorhandenen C++17-Stand ab. Es beschreibt keine Zielarchitektur als bereits umgesetzt. Insbesondere existieren derzeit **kein** `MonitorService`, `Scheduler`, `IClock`, `StatusPresenter` oder `CsvExporter` und **kein** historischer Zustandsautomat.

Die zentrale Orchestrierung liegt in `Application::run()` und `Application::runIteration()`. Austauschbare Ports gibt es aktuell für Netzwerkprüfung (`INetworkProbe`) und Speicherung (`IMeasurementStore`).

## 2. Architekturüberblick

```text
CLI / main.cpp
    → ApplicationOptions
    → Application-Zyklus
        → ConfigLoader: devices.csv + optionale server_metrics.csv
        → INetworkProbe: SystemPingProbe oder SimulationProbe
        → evaluateHealth: aktuelle Messung klassifizieren
        → IMeasurementStore: CSV oder optional SQLite
        → DashboardGenerator: statische HTML-Datei
        → writeStatusJson: optionaler Maschinenstatus als JSON
        → Logger: lokale Logdatei
```

Wesentliche Entscheidungen:

- **C++17 und CMake:** portable Kernbasis mit kleinen Windows-/POSIX-Zweigen.
- **Sichere Prozessausführung:** Der reale Ping wird ohne Shell gestartet; die IPv6-Adresse ist ein einzelnes Argument.
- **Snapshot-Modell:** Jeder Zyklus erzeugt unabhängige `Measurement`-Objekte. Frühere Statuswerte beeinflussen die aktuelle Bewertung nicht.
- **CSV zuerst:** CSV ist ohne Zusatzabhängigkeit verfügbar und der Standard.
- **SQLite optional:** Nur bei erfolgreichem CMake-Fund wird `SqliteMeasurementStore` mitgebaut.
- **Ausgabekanäle:** Die Anwendung erzeugt HTML und optional JSON. In der befristeten GitLab-Demo stellt ein separater HTTP-Server beide Dateien über Loopback bereit.
- **Parallelität:** Aktive Geräte werden in `std::async(std::launch::async, ...)`-Batches verarbeitet; `--jobs` begrenzt die gleichzeitig laufenden Probes.

## 3. Bausteine und Verantwortungen

| Baustein | Tatsächliche Verantwortung |
|---|---|
| `main` | CLI parsen, Optionen validieren, Hilfe/Version ausgeben, Exit-Codes 0/2/3/4 weiterreichen |
| `ApplicationOptions` | Pfade, Backend, Timeout, Intervall, Iterationen, Parallelitätsgrenze, Simulation, Dashboard und Pflichtstatus der Metrikdatei |
| `Application` | Probe und Store erzeugen beziehungsweise injizieren, Zyklusschleife, Signalbehandlung und Iteration orchestrieren |
| `ConfigLoader` | Geräte- und Metrik-CSV laden und validieren |
| `INetworkProbe` | Port für genau eine Geräteprüfung |
| `SystemPingProbe` | Betriebssystem-Ping als Kindprozess starten und Latenz auslesen |
| `SimulationProbe` | reproduzierbares Ergebnis aus Name und IPv6-Adresse erzeugen |
| `evaluateHealth` | aktuelles Probe-Ergebnis und optionale Metriken stateless klassifizieren |
| `IMeasurementStore` | Messungen anhängen, Historie lesen und Verfügbarkeit aggregieren |
| `CsvMeasurementStore` | validierte Batches in die Standardhistorie schreiben, einlesen und Verfügbarkeit streamend aggregieren |
| `SqliteMeasurementStore` | optionales SQLite-Backend mit Transaktion und vorbereitetem Insert |
| `DashboardGenerator` | jüngsten Zyklus und aggregierte Verfügbarkeit als statische, HTML-escaped Seite atomar ersetzen |
| `writeStatusJson` | jüngsten vollständigen Zyklus als JSON mit Schemaversion und Simulationskennzeichen schreiben |
| `writeOutputFile` | HTML und JSON über eine vollständig geschriebene temporäre Datei ersetzen |
| `Logger` | threadsicher Start, Zyklusabschluss, Infrastrukturfehler und Ende in Datei protokollieren |

## 4. Datenmodell

### `Device`

| Feld | Typ | Bedeutung |
|---|---|---|
| `name` | `std::string` | case-insensitiv eindeutige Identität und Anzeigename |
| `ipv6Address` | `std::string` | validiertes IPv6-Literal, optional mit Scope |
| `location` | `std::string` | Standorttext |
| `role` | `std::string` | Rolle, zum Beispiel Router oder Server |
| `enabled` | `bool` | bestimmt, ob das Gerät im Zyklus geprüft wird |

### Messdatentypen

- `ServerMetrics`: `cpuPercent`, `memoryPercent`, `diskPercent` als Werte 0–100.
- `ProbeError`: `None`, `Timeout`, `Unreachable`, `ToolMissing`, `InternalError`.
- `ProbeResult`: `reachable`, optionale `latencyMs`, `error`, `detail`.
- `HealthStatus`: `Healthy`, `Warning`, `Critical`, `Offline`, `Unknown`; persistiert in Großschreibung.
- `Measurement`: UTC-Zeitstempel, vollständiges `Device`, `ProbeResult`, optionale `ServerMetrics`, `HealthStatus`.

## 5. Klassendiagramm des Ist-Stands

```mermaid
classDiagram
    direction LR

    class ApplicationOptions {
      +devicesPath: path
      +metricsPath: path
      +storagePath: path
      +dashboardPath: path
      +statusJsonPath: optional~path~
      +logPath: path
      +storageBackend: StorageBackend
      +timeout: milliseconds
      +interval: seconds
      +iterations: unsigned
      +maxParallel: unsigned
      +simulationMode: bool
      +dashboardEnabled: bool
      +metricsFileRequired: bool
    }

    class Application {
      -options: ApplicationOptions
      -probe: INetworkProbe
      -store: IMeasurementStore
      +Application(options)
      +Application(options, probe, store)
      +run() int
      -runIteration() IterationResult
    }

    class ConfigLoader {
      +loadDevices(path) DeviceList
      +loadServerMetrics(path, missingAllowed) MetricMap
    }

    class Device {
      +name: string
      +ipv6Address: string
      +location: string
      +role: string
      +enabled: bool
    }

    class ServerMetrics {
      +cpuPercent: double
      +memoryPercent: double
      +diskPercent: double
    }

    class ProbeResult {
      +reachable: bool
      +latencyMs: optionalDouble
      +error: ProbeError
      +detail: string
    }

    class Measurement {
      +timestamp: time_point
      +device: Device
      +probe: ProbeResult
      +metrics: optionalMetrics
      +status: HealthStatus
    }

    class INetworkProbe {
      <<interface>>
      +probe(device, timeout) ProbeResult
    }

    class SystemPingProbe {
      +probe(device, timeout) ProbeResult
      +parseLatency(output) optionalDouble
    }

    class SimulationProbe {
      +probe(device, timeout) ProbeResult
    }

    class IMeasurementStore {
      <<interface>>
      +append(measurements) void
      +readAll() MeasurementList
      +readAvailability() AvailabilityByDevice
    }

    class CsvMeasurementStore {
      -path: path
      +append(measurements) void
      +readAll() MeasurementList
      +readAvailability() AvailabilityByDevice
    }

    class SqliteMeasurementStore {
      -impl: Impl
      +append(measurements) void
      +readAll() MeasurementList
      +readAvailability() AvailabilityByDevice
    }

    class DashboardGenerator {
      +write(outputPath, latest, availability) void
    }

    class Logger {
      -path: path
      -mutex: mutex
      +info(message) void
      +warning(message) void
      +error(message) void
    }

    Application *-- ApplicationOptions
    Application --> ConfigLoader
    Application --> INetworkProbe
    Application --> IMeasurementStore
    Application --> DashboardGenerator
    Application --> Logger
    SystemPingProbe ..|> INetworkProbe
    SimulationProbe ..|> INetworkProbe
    CsvMeasurementStore ..|> IMeasurementStore
    SqliteMeasurementStore ..|> IMeasurementStore : nur mit SQLite3
    ConfigLoader --> Device
    ConfigLoader --> ServerMetrics
    INetworkProbe --> ProbeResult
    Measurement *-- Device
    Measurement *-- ProbeResult
    Measurement o-- ServerMetrics
    IMeasurementStore --> Measurement
```

`evaluateHealth` ist bewusst eine freie, reine Funktion und deshalb nicht als erfundene `StateEvaluator`-Klasse dargestellt.

## 6. Sequenzdiagramm eines tatsächlichen Zyklus

```mermaid
sequenceDiagram
    autonumber
    actor Operator as Betrieb
    participant Main as main / CLI
    participant App as Application
    participant Config as ConfigLoader
    participant Probe as INetworkProbe
    participant Eval as evaluateHealth
    participant Store as IMeasurementStore
    participant Dash as DashboardGenerator
    participant Log as Logger

    Operator->>Main: netwatch6 [Optionen]
    Main->>App: Application(options)
    App->>Probe: makeNetworkProbe(simulationMode)
    App->>Store: makeMeasurementStore(backend, path)
    Main->>App: run()
    App->>Log: Start protokollieren

    loop bis Iterationszahl erreicht oder SIGINT/SIGTERM
        App->>Config: loadDevices(devicesPath)
        Config-->>App: validierte Geräte
        App->>Config: loadServerMetrics(metricsPath, !metricsFileRequired)
        Config-->>App: Metriken nach Gerätename

        par höchstens maxParallel std::async-Aufgaben je Batch
            App->>Probe: probe(device, timeout)
            Probe-->>App: ProbeResult
            App->>Eval: evaluateHealth(probe, optionale Metriken)
            Eval-->>App: HealthStatus
        end

        App->>Store: append(latest)
        alt Dashboard aktiviert
            App->>Store: readAvailability()
            Store-->>App: aggregierte Verfügbarkeit
            App->>Dash: write(path, latest, availability)
        end
        App->>Log: Zyklusabschluss protokollieren
        App->>App: bis zum nächsten steady_clock-Termin warten
    end

    App->>Log: Ende protokollieren
    App-->>Main: 0 oder 4
    Main-->>Operator: Prozessende
```

Ein Probe-Fehler eines Geräts wird innerhalb des Future in `ProbeResult{InternalError}` überführt. Sind in allen abgeschlossenen Zyklen sämtliche Probes wegen `ToolMissing` oder `InternalError` operativ nicht ausführbar, wird dies protokolliert und mit Exit-Code `4` gemeldet. Fehler beim Laden, Speichern oder Rendern werden vor dem erneuten Werfen ins Betriebslog geschrieben und führen am äußeren Prozessrand zu Exit-Code `3`.

## 7. Reale Ping-Ausführung

`SystemPingProbe` verwendet keine Raw Sockets. Vor dem Start wird die IPv6-Adresse validiert. Anschließend wird je Plattform ein Kindprozess mit getrennten Argumenten gestartet:

- Windows: `CreateProcessW` mit `PING.EXE -6 -n 1 -w <ms> <adresse>`,
- Linux/POSIX: `posix_spawnp` mit `ping -6 -n -c 1 -W <sekunden> <adresse>`,
- macOS-Zweig: `ping6 -n -c 1 -W <ms> <adresse>`.

Der Exit-Code entscheidet primär über Erreichbarkeit. Die Ausgabe wird nur für Detailtext und die optionale Latenz ausgewertet. Punkt- und Komma-Dezimaltrennzeichen sowie `<1ms` werden berücksichtigt. Bei Überschreitung des eigenen Prozesslimits wird das Kind beendet.

## 8. Statusentscheidung statt Zustandsautomat

```mermaid
flowchart TD
    A[ProbeResult + optionale ServerMetrics] --> B{ToolMissing oder InternalError?}
    B -- ja --> U[UNKNOWN]
    B -- nein --> C{reachable?}
    C -- nein --> O[OFFLINE]
    C -- ja --> D{Latenz >= 500 ms oder Metrik >= 95 %?}
    D -- ja --> K[CRITICAL]
    D -- nein --> E{Latenz >= 150 ms oder Metrik >= 80 %?}
    E -- ja --> W[WARNING]
    E -- nein --> H[HEALTHY]
```

Diese Entscheidung nutzt ausschließlich die aktuelle Messung. Eine Folge wie `OFFLINE, OFFLINE, HEALTHY` wird nicht geglättet und besitzt keine Recovery-Regel. Eine historische Fehlerschwelle ist ein Backlog-Thema.

## 9. Persistenzmodell

### CSV – Standard

Der Standardpfad ist `data/measurements.csv`. Die tatsächliche Spaltenfolge lautet:

```csv
timestamp_utc,name,ipv6,location,role,status,reachable,latency_ms,probe_error,cpu_percent,memory_percent,disk_percent,detail
```

- UTC wird als `YYYY-MM-DDTHH:MM:SSZ` geschrieben.
- Optionale Latenz und Metriken bleiben bei Nichtvorhandensein leer.
- Der Header wird nur bei neuer oder leerer Datei geschrieben.
- Alle Felder werden über `encodeCsvField` kodiert.
- Ein Batch wird vollständig validiert und serialisiert, bevor der erste Schreibzugriff erfolgt.
- Eine Sidecar-Dateisperre serialisiert kooperierende NetWatch6-Instanzen; unvollständige Dateiendungen werden nicht erweitert.
- `readAvailability()` durchläuft die Historie streamend und liefert nur Zähler an das Dashboard; der Speicherbedarf ist damit konstant, die Laufzeit wächst aber weiterhin mit der Historie.

### SQLite – optionaler Build-Adapter

Wenn `NETWATCH6_WITH_SQLITE=ON` und `find_package(SQLite3 QUIET)` erfolgreich ist, wird `NETWATCH6_HAS_SQLITE=1` gesetzt und `SqliteMeasurementStore` mitgebaut. Andernfalls bleibt CSV verfügbar.

Das Backend verwendet derzeit eine Tabelle `measurements` mit denselben fachlichen Spalten, Plausibilitäts-Constraints, einen Index auf `(name, timestamp_utc)`, WAL-Modus und eine Transaktion pro `append`-Aufruf. Es gibt noch keine separate `devices`-Tabelle und keine versionierte Schema-Migration.

## 10. Verteilungsdiagramm

```mermaid
flowchart LR
    subgraph HOST[«device» Management-Station]
        subgraph PROC[«executionEnvironment» Windows / Linux / macOS]
            BIN[«artifact» netwatch6]
            PING[«executable» ping / ping6 / PING.EXE]
            DEV[«artifact» config/devices.csv]
            MET[«artifact» config/server_metrics.csv]
            CSV[(«artifact» data/measurements.csv)]
            SQL[(«artifact» optionale SQLite-Datei)]
            HTML[«artifact» dashboard/index.html]
            LOG[«artifact» logs/netwatch6.log]

            BIN -->|liest| DEV
            BIN -->|liest optional| MET
            BIN -->|startet ohne Shell| PING
            BIN -->|Standardbackend| CSV
            BIN -.->|nur wenn eingebaut und gewählt| SQL
            BIN -->|erzeugt statisch| HTML
            BIN -->|schreibt| LOG
        end
    end

    subgraph IPV6[«network» freigegebenes IPv6-Labornetz]
        HH[«device» Ziele HH]
        HL[«device» Ziele HL]
        B[«device» Ziele B]
        M[«device» Ziele M]
    end

    PING -.->|IPv6 Echo Request/Reply| HH
    PING -.->|IPv6 Echo Request/Reply| HL
    PING -.->|IPv6 Echo Request/Reply| B
    PING -.->|IPv6 Echo Request/Reply| M
    Browser[«device» lokaler Browser] -->|öffnet Datei, kein HTTP| HTML
```

## 11. Sicherheit und Robustheit

- Geräteadressen werden vor Prozessstart als IPv6-Literal validiert.
- Es wird kein zusammengesetzter Shell-String ausgeführt.
- Prozessausgabe ist auf eine begrenzte Größe beschränkt.
- CSV-Eingaben und Metrikbereiche werden validiert.
- Dashboardinhalte werden HTML-escaped.
- Dashboard-Tempdateien werden exklusiv angelegt, vollständig synchronisiert und erst danach atomar ersetzt.
- SQLite-Inserts verwenden gebundene Parameter und eine Transaktion.
- Logger serialisiert Schreibzugriffe mit einem Mutex.
- NetWatch6 prüft nur explizit konfigurierte Geräte und verändert sie nicht.

Noch offene Risiken:

- die Parallelität ist per `--jobs` begrenzt, verwendet aber noch keinen langlebigen Worker-Pool,
- fremde Programme, die die Sidecar-Sperre nicht verwenden, können die CSV-Datei weiterhin parallel verändern,
- die CSV-Verfügbarkeitsaggregation scannt bei jedem Dashboard-Zyklus die komplette Historie,
- ein Stoppsignal beendet laufende Probes nicht sofort; das erlaubte Einzelzeitlimit ist deshalb auf 60 Sekunden begrenzt,
- SQLite hat noch keine Schema-Versionierung,
- ein SQLite-Roundtrip ist bedingt automatisiert; CLI-, echtes Prozess-Ping-, Signal-, Migrations- und weitere SQLite-Fehlerpfade sind noch nicht vollständig automatisiert getestet.

## 12. Expliziter Architektur-Backlog

Folgende Elemente sind mögliche Weiterentwicklungen und dürfen nicht als Ist-Stand dargestellt werden:

- konfigurierbare Fehlversuchs-/Recovery-Schwellen und gespeicherter Gerätezustand,
- langlebiger Worker-Pool für sehr große Gerätebestände,
- injizierbare Uhr für vollständig deterministische Zyklustests,
- expliziter Anwendungsservice bei wachsendem Funktionsumfang,
- TCP-/SNMP-Probe als weitere `INetworkProbe`-Implementierung,
- Zeitraumabfragen und Exportservice,
- Datenbankmigrationen,
- HTTP/API nur nach eigener Authentisierungs-, Autorisierungs- und Betriebskonzeption.
