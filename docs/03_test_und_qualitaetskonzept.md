# NetWatch6 – Test- und Qualitätskonzept

## 1. Zweck und Stand

Dieses Konzept trennt vorhandene Nachweise von geplanten Ergänzungen. Der aktuelle Build registriert genau **ein** CTest-Ziel `netwatch6_tests`. Dieses selbstständige C++-Testprogramm führt im CSV-Build **11 benannte Tests** und bei eingebautem SQLite **einen 12. bedingten Test** aus. Es benötigt kein externes Testframework.

Abgedeckt sind Domänenlogik, CSV-Verarbeitung, Konfigurationsloader, Simulation, Persistenz, Dashboard und ein injizierter Anwendungszyklus. Ein SQLite-Roundtrip wird in SQLite-Builds automatisiert geprüft. Ein echter Ende-zu-Ende-Test mit dem Betriebssystem-Ping, CLI-Prozess und Signalbehandlung ist noch nicht automatisiert.

## 2. Qualitätsziele

| Merkmal | Ziel | Aktueller Nachweis |
|---|---|---|
| Funktionale Eignung | konfigurierte IPv6-Geräte korrekt messen und bewerten | Parser-, Status- und Anwendungszyklustests |
| Sicherheit | keine Shell-Injection und kein ungeescaptes HTML | IPv6-Injektions-Negativtest, Dashboard-Escaping-Test |
| Zuverlässigkeit | CSV-Historie wieder lesbar und UTC stabil | Store- und Zeitstempeltests |
| Wartbarkeit | Probe und Store über Interfaces injizierbar | `CountingProbe`, `UnavailableProbe` und `MemoryStore` im Integrationstest |
| Portabilität | C++17/CMake, Windows-/POSIX-Pingadapter | Compilerwarnungen; echte Plattformmatrix über CI vorgesehen |
| Nachvollziehbarkeit | benannte Tests und eindeutiger Rückgabecode | Ausgabe `[OK]`/`[FAIL]` und dynamische Zusammenfassung `n/11` oder `n/12` |

## 3. Testaufbau

`tests/test_main.cpp` enthält:

- einfache Helfer `expect` und `expectThrows`,
- temporäre Dateien unter einem eindeutigen Verzeichnis im System-Temp,
- `CountingProbe` und `UnavailableProbe` als Fakes für `INetworkProbe`,
- `MemoryStore` als Fake für `IMeasurementStore`,
- eine Liste aus Testname und Lambda,
- Rückgabecode `0` nur, wenn alle in der Buildvariante aktiven Tests erfolgreich sind.

CTest startet dieses Programm als einen Testfall. Die 11 beziehungsweise 12 internen Prüfungen sind in der Konsolenausgabe einzeln sichtbar; CMake setzt für das CTest-Ziel ein Zeitlimit von 30 Sekunden.

Typischer lokaler Ablauf:

```text
cmake -S . -B build -DNETWATCH6_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

SQLite ist für die 11 Basistests nicht erforderlich. Wird es gefunden und aktiviert, kommt der bedingte Test automatisch hinzu.

## 4. Inventar: 11 Basistests plus bedingter SQLite-Test

| Nr. | Testname / Gegenstand | Stufe | Wesentliche Assertion |
|---:|---|---|---|
| 1 | IPv6-Validierung akzeptiert echte Literale und blockiert Injektion | Unit | `::1`, GUA und Scope gültig; IPv4, Shellzeichen und fehlerhafte Syntax ungültig |
| 2 | CSV-Parser verarbeitet Kommas und Anführungszeichen | Unit | quoted comma, escaped quote und Encode/Parse-Roundtrip |
| 3 | Gerätekonfiguration wird validiert | Integration Datei/Loader | zwei Geräte ladbar; `false` erkannt; doppelte Namen case-insensitiv abgewiesen |
| 4 | Metriken sind zweite Datenquelle und bleiben im Wertebereich | Integration Datei/Loader | Metrikzuordnung; Werte > 100, `NaN` und doppelte Gerätenamen werden abgewiesen |
| 5 | Lokalisierte Ping-Latenzen werden gelesen | Unit | `12.7 ms`, `12,7ms` und `<1ms` korrekt interpretiert |
| 6 | Statusregeln unterscheiden Netz- und Infrastrukturfehler | Unit | `HEALTHY`, `WARNING`, `OFFLINE`, `UNKNOWN`, `CRITICAL` anhand repräsentativer Werte |
| 7 | Simulation ist reproduzierbar | Unit | identisches Gerät liefert trotz anderem Timeout dieselbe Erreichbarkeit und Latenz |
| 8 | CSV-Speicher schreibt Header einmal und liest verlustfrei | Integration Store | exakter Double-Roundtrip, Batch-Vorvalidierung, Schema-, Teilmetrik- und Verfügbarkeitsprüfung |
| 9 | Dashboard escaped nicht vertrauenswürdige Texte | Integration Ausgabe | `<script>` erscheint nicht roh; escapte Darstellung ist vorhanden |
| 10 | Kompletter Anwendungszyklus kombiniert beide Datenquellen | Integration Anwendung | drei Geräte, Metrikzuordnung, Dashboard, Parallelitätsgrenze und Exit-Code 4 bei komplett fehlender Probe-Infrastruktur |
| 11 | UTC-Zeitstempel hat einen stabilen Roundtrip | Unit | `parseTimestamp` und `formatTimestamp` ergeben wieder denselben UTC-Text |
| 12, nur SQLite-Build | SQLite speichert und aggregiert Messungen | Integration Store | Schemaerzeugung, Insert/Readback und Verfügbarkeitsaggregation in temporärer Datenbank |

## 5. Unit-Teststrategie

Unit-Tests prüfen Logik ohne reales Netz und möglichst ohne Dateisystem. Im Ist-Stand betrifft das:

- IPv6-Validierung,
- CSV-Zeilenparser und Encoder,
- Ping-Latenzparser,
- `evaluateHealth`,
- deterministische `SimulationProbe`,
- UTC-Formatierung.

### Implementierte Statusregeln

Die Bewertung ist stateless; es gibt keinen Zustandsautomaten und keine Fehlerschwelle.

| Eingabe | Erwarteter Status |
|---|---|
| `ProbeError::ToolMissing` oder `InternalError` | `UNKNOWN` |
| `reachable == false` bei Timeout/Unerreichbarkeit | `OFFLINE` |
| erreichbar, Latenz ≥ 500 ms | `CRITICAL` |
| erreichbar, Latenz ≥ 150 ms und < 500 ms | `WARNING` |
| erreichbar, eine Servermetrik ≥ 95 % | `CRITICAL` |
| erreichbar, eine Servermetrik ≥ 80 % und < 95 % | `WARNING` |
| erreichbar, keine Warn-/Kritikschwelle | `HEALTHY` |

### Noch zu ergänzende Unit-Tests

- Grenzwerte exakt bei und knapp unter 80, 95, 150 und 500,
- alle `ProbeError`- und `HealthStatus`-String-Roundtrips,
- Link-Local-Adresse ohne beziehungsweise mit unterschiedlichen Scope-Formen,
- CSV-BOM, CRLF, Leerfelder und fehlerhafte Quote-Folgen,
- CLI-Zahlenparser und unzulässige Optionskombinationen,
- Simulation sowohl für den deterministischen Timeout- als auch Erfolgszweig,
- Logger-Format und Fehlerfall bei nicht schreibbarem Pfad.

## 6. Integrationsteststrategie

### Bereits vorhanden

1. **Datei → `ConfigLoader` → Domänenobjekte**  
   Geräte und Metriken werden aus temporären CSV-Dateien geladen; Negativfälle werden geprüft.

2. **`CsvMeasurementStore` → Datei → `readAll()` / `readAvailability()`**  
   Vorvalidiertes Batch-Schreiben, verlustfreies Rücklesen, Schema- und Teilmetrikfehler sowie Aggregation.

3. **`DashboardGenerator` → HTML-Datei**  
   Nicht vertrauenswürdige Inhalte werden escaped.

4. **`Application` → Fake Probe → Memory Store → Dashboard**  
   Ein kompletter einzelner Zyklus kombiniert drei Geräte mit der Metrikquelle, hält `maxParallel=2` ein und prüft den vollständigen Infrastrukturfehler ohne echtes Netzwerk.

5. **`SqliteMeasurementStore` → temporäre Datenbank**, bedingt bei `NETWATCH6_HAS_SQLITE=1`  
   Speichern, Rücklesen und Aggregieren einer Messung.

### Geplante Ergänzungen

- aktive und deaktivierte Geräte gemeinsam im selben Anwendungszyklus,
- Probe-Exception wird zu `ProbeError::InternalError` und `UNKNOWN`, ohne andere Futures zu verlieren,
- mehrere Iterationen mit temporärer CSV-Historie,
- Dashboard aus mehreren historischen Zyklen; die Store-Aggregation selbst ist bereits geprüft,
- nicht beschreibbarer CSV-, Dashboard- oder Logpfad,
- erweiterte SQLite-Fehlerfallsuite: Rollback mehrerer Zeilen, Teilmetriken, `NULL`, beschädigtes Schema, Sperrkonflikt und spätere Migration,
- kontrollierte Fake-Ping-Executable für Exit-Code 0, negativen Exit-Code, Timeout und fehlendes Werkzeug,
- CLI als Unterprozess mit Exit-Codes 0, 2, 3 und 4.

## 7. Ende-zu-Ende-Tests

### Aktueller Stand

Der vorhandene Test „Kompletter Anwendungszyklus“ ist ein **In-Process-Integrationstest**, kein vollständiger Systemtest: CLI, reales Ping-Programm, Standard-Store-Auswahl und Betriebssystemsignal werden durch Injektion beziehungsweise direkten Methodenaufruf umgangen.

### Geplante Systemtests

| ID | Aufruf / Szenario | Erwartung |
|---|---|---|
| E2E-01 | `netwatch6 --simulate --once` mit Fixture-CSV | Exit 0, CSV-Zeilen, Log und HTML entstehen |
| E2E-02 | `netwatch6 --devices <fixture> --once` gegen freigegebenes `::1` | reales Plattform-Ping führt zu `HEALTHY` oder klar erklärtem Umgebungsfehler |
| E2E-03 | ungültige CLI-Kombination `--once --interval 10` | Exit 2 und Hilfe auf Fehlerausgabe |
| E2E-04 | fehlende Gerätedatei | Exit 3 und verständliche Meldung |
| E2E-05 | `--interval 1 --iterations 2 --simulate` | genau zwei Zyklen werden persistiert |
| E2E-06 | Dauerbetrieb und `Ctrl+C` | kontrolliertes Ende und Logeintrag ohne beschädigte Ausgabe |
| E2E-07 | `--sqlite <datei>` in Build mit SQLite3 | SQLite-Historie und Dashboard funktionieren |
| E2E-08 | `--sqlite <datei>` in Build ohne SQLite3 | klare Ablehnung; CSV-Build bleibt nutzbar |
| E2E-09 | Realmodus ohne verfügbares Ping-Werkzeug | `UNKNOWN`-Messungen, `ERROR` im Log und Exit 4 |

Packet Tracer belegt die logische IPv6-Konfiguration, aber nicht den C++-E2E-Pfad. Ein simuliertes Packet-Tracer-Netz ist nicht automatisch vom Hostprozess erreichbar.

## 8. Testdaten und Isolation

- Produktive oder fremde Netze werden nicht gescannt.
- Tests verwenden Dokumentationsadressen, ULA oder ausdrücklich freigegebene Laborziele.
- Dateitests erzeugen ein eindeutiges temporäres Verzeichnis.
- Der Test räumt ausschließlich dieses eigene Verzeichnis auf.
- Echte Ping-Tests sind als umgebungsabhängig getrennt zu kennzeichnen.
- `config/devices.csv` und `config/server_metrics.csv` dienen als Demo, nicht als veränderliche Testablage.
- SQLite-Tests verwenden immer eine neue temporäre Datenbank.

## 9. Rückverfolgbarkeit

| Story | Vorhandener Nachweis | Lücke |
|---|---|---|
| NW6-01 Build | CTest-Registrierung in CMake | Plattformmatrix außerhalb dieses Tests |
| NW6-02 Geräte-CSV | Tests 1 und 3 | weitere Header-/Scope-Grenzfälle |
| NW6-03 Metriken | Test 4 und Test 10 | leere Datei und unbekannte Referenz als eigener Testfall |
| NW6-04 System-Ping | Test 5 | echter Kindprozess/Timeout nicht automatisiert |
| NW6-05 Simulation | Test 7 | Timeoutzweig nicht garantiert separat geprüft |
| NW6-06 Status | Test 6 | exakte Grenzwertmatrix ergänzen |
| NW6-07 Zyklen | Test 10 für einen Zyklus | Intervall, Mehrfachlauf und SIGINT |
| NW6-08 CSV | Test 8 | konkurrierender Prozesszugriff |
| NW6-09 SQLite | bedingter Test 12 | erweiterte Fehlerfall- und Migrationssuite erforderlich |
| NW6-10 Dashboard | Tests 8, 9 und 10 | Mehrzyklusdarstellung und Fehler beim atomaren Austausch |
| NW6-11 Logging/CLI | indirekt im Anwendungstest | eigener CLI-/Logger-Test |
| NW6-12 Testsystem | Rückgabecode und 11/12 Testnamen | maschinenlesbare Einzeltestfälle wären Ausbau |

## 10. Zusätzliche Qualitätssicherungsmaßnahmen

Neben Unit-, Integrations- und Systemtests werden folgende Maßnahmen eingesetzt beziehungsweise als Release-Gate vorgesehen.

### 10.1 Compilerwarnungen

- MSVC: `/W4 /permissive- /EHsc /utf-8`,
- GCC/Clang: `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`,
- neue ungeklärte Warnungen im Projektcode sind nicht zulässig.

### 10.2 Vier-Augen-Review

Review-Schwerpunkte sind Prozessargumente, Validierung, Ressourcenfreigabe, CSV-/HTML-Escaping, SQLite-Bindings, Fehlerpfade und Übereinstimmung der Dokumentation mit dem Code.

### 10.3 Statische Analyse

`clang-tidy` und/oder `cppcheck` sollen Lebensdauer, verdächtige Konvertierungen, nicht behandelte Rückgabewerte und Modern-C++-Probleme prüfen. Unterdrückungen benötigen eine konkrete Begründung.

### 10.4 Dynamische Analyse

AddressSanitizer und UndefinedBehaviorSanitizer werden auf einer unterstützten Toolchain eingesetzt. Wegen paralleler Futures ist ThreadSanitizer bei unterstützter Plattform zusätzlich sinnvoll.

### 10.5 Einheitliche Formatierung

Ein festgelegtes `clang-format`-Profil reduziert Stilkonflikte. Formatierung ersetzt weder Review noch Tests.

### 10.6 Abhängigkeits- und Lizenzprüfung

Der Standardbuild verwendet keine SQLite-Laufzeitabhängigkeit. Wird SQLite eingebunden, werden gefundene Version, Lizenzhinweis und Buildnachweis dokumentiert. Betriebssystem-Ping und Plattformvoraussetzungen gehören in die Betriebsunterlagen.

### 10.7 Sicherheitsreview

Vor Release werden besonders geprüft:

- bleibt Prozessstart shell-frei,
- werden nur valide IPv6-Literale übergeben,
- sind Dashboardtexte vollständig HTML-escaped,
- verwenden SQLite-Zugriffe gebundene Parameter,
- gelangen keine Secrets in Konfiguration, CSV-Historie oder Logs?

## 11. Fehlerklassifikation

| Schwere | Beschreibung | Beispiel | Reaktion |
|---|---|---|---|
| S1 – kritisch | Sicherheitsproblem oder Datenverlust | Argumentinjektion startet fremden Befehl | Release-Stopp |
| S2 – hoch | Kernfunktion liefert fachlich falsches Ergebnis | `ToolMissing` wird als `OFFLINE` bewertet | vor Release beheben |
| S3 – mittel | Teilfunktion eingeschränkt | lokalisierte Latenz bleibt leer | priorisieren und dokumentieren |
| S4 – niedrig | kosmetisch oder geringe Dokumentationsabweichung | Tabellenspalte nicht optimal ausgerichtet | Backlog |

## 12. Definition of Done

Eine Story ist nur „Done“, wenn alle zutreffenden Punkte erfüllt sind:

- Akzeptanzkriterien sind umgesetzt und nachvollziehbar geprüft.
- Debug- und Release-Build funktionieren mit der vereinbarten C++17-/CMake-Toolchain.
- Der Projektcode erzeugt keine neuen ungeklärten Compilerwarnungen.
- Passende Unit- und Integrationsprüfungen wurden ergänzt.
- Ein vorhandener Test wird korrekt als Unit-, Integration- oder E2E-Test bezeichnet.
- CSV bleibt funktionsfähig, auch wenn SQLite3 nicht gefunden wurde.
- Bei SQLite-Änderungen läuft die bedingte SQLite-Suite in einem SQLite-fähigen Build.
- Eine zweite Person hat Änderungen an Prozessstart, Parsern, Persistenz oder HTML-Ausgabe geprüft.
- Eingaben, Fehlerpfade und Grenzwerte sind abgedeckt.
- Es werden keine Secrets, produktiven Adressen oder unautorisierten Ziele eingecheckt.
- Architektur-, Betriebs- und Testdokumentation entsprechen dem tatsächlichen Code.
- Nicht implementierte Ideen sind als Backlog gekennzeichnet.
- Das Inkrement ist im Simulationsmodus demonstrierbar; ein realer Netztest wird nur in freigegebener Umgebung durchgeführt.

## 13. Release-Testbericht

Der Bericht enthält Datum, Version/Commit, Compiler und Betriebssystem, SQLite-Unterstützung laut `--version`, CTest-Ergebnis, Ausgabe `11/11 Tests erfolgreich` im CSV- oder `12/12 Tests erfolgreich` im SQLite-Build, Ergebnis der geplanten E2E-Szenarien, offene Fehler nach Schwere sowie bekannte Plattform- und Laborgrenzen. Übersprungene Tests werden nicht als bestanden gezählt.
