# NetWatch6

NetWatch6 ist ein C++17-Prototyp zur Überwachung einer standortübergreifenden, reinen IPv6-Infrastruktur. Das Projekt verbindet die LF9-Netzplanung für Hamburg, Lübeck, Berlin und München mit den LF8-Themen Softwareentwicklung, Datenverarbeitung, Persistenz, Tests und CI/CD.

Der aktuelle Stand ist direkt nutzbar: NetWatch6 liest eine Geräteliste, validiert IPv6-Literale, prüft Ziele parallel per IPv6-Ping oder reproduzierbarer Simulation, kombiniert die Ergebnisse mit Servermetriken, bewertet den Zustand, speichert den Verlauf und erzeugt ein selbstenthaltenes HTML-Dashboard.

## Projekt im Git öffnen

Der Projektordner `NetWatch6` ist ein lokales Git-Repository. Das daneben abgelegte `NetWatch6.bundle` enthält den Quellstand und die Commit-Historie von `main`. Es lässt sich mit installiertem Git auch offline in einen neuen Ordner klonen. Öffne dafür die Eingabeaufforderung im Ordner, in dem das Bundle liegt:

```cmd
git clone --branch main NetWatch6.bundle NetWatch6-Git
cd NetWatch6-Git
git log --oneline
```

Im Repository stehen der C++-Quellcode, die Projektunterlagen, die Packet-Tracer-Datei, das interaktive HTML-Dashboard und die CMD-Demo. Die Build-Ausgaben, Messprotokolle und separat ausgelieferte Windows-EXE gehören zum jeweiligen Lauf oder Abgabepaket. Für die Laboreinrichtung gibt es die Pi-Gerätevorlage. Die persönliche Konfiguration `config/pi_devices.csv` bleibt lokal.

Im bereits vorhandenen Projektordner zeigt `git status` die eigenen Änderungen. `git diff` zeigt die noch nicht bereitgestellten Änderungen im Detail. Für die Vorführung der Offline-Demo genügt `demo-cmd.cmd`. Ein Upload zu GitHub oder GitLab ist ein eigener Schritt.

## Was bereits umgesetzt ist

- C++17 und CMake, ohne verpflichtende Drittbibliothek
- objektorientierte, austauschbare Netzwerk- und Speicheradapter
- echte IPv6-Pings unter Windows, Linux und macOS
- sicherer Prozessstart ohne zusammengesetzte Shell-Befehle
- eigener Prozess-Timeout; ein hängender Ping wird beendet
- reproduzierbarer Simulationsmodus für Präsentation und CI
- zwei Datenquellen: `devices.csv` und `server_metrics.csv`
- Status `HEALTHY`, `WARNING`, `CRITICAL`, `OFFLINE` und `UNKNOWN`
- CSV-Historie als Standard; SQLite optional, wenn SQLite3 beim Build gefunden wird
- responsives, lokal erzeugtes HTML-Dashboard ohne CDN oder Webserver
- optionaler JSON-Status für maschinelle Weiterverarbeitung und lokale HTTP-Demo
- periodischer Betrieb mit kontrolliertem Abbruch über `Ctrl+C`
- 11 dependency-freie Unit- und Integrationstests; mit SQLite steht ein 12. Test bereit
- GitHub-Actions- und GitLab-CI-Pipeline
- Multi-Stage-Dockerfile für einen unprivilegierten Simulationslauf
- deutsche Projektdokumentation, UML, Testkonzept, Scrum-Vorlagen, Open-/Closed-Source-Analyse und LF9-IPv6-Plan
- echte Packet-Tracer-8.2.2-Topologie (`NetWatch6-IPv6.pkt`) mit vier Standorten; IPv6-Pings HH→HL/B/M und zum Monitoring-VLAN jeweils mit 4/4 Antworten

## Schnellstart

Voraussetzungen sind ein C++17-Compiler und CMake ab Version 3.20. SQLite ist optional.

```powershell
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Danach aus dem Projektstamm im Simulationsmodus starten. Bei einem Multi-Config-Generator wie Visual Studio liegt die Datei typischerweise unter `build/dev/Debug`, bei einem Single-Config-Generator direkt unter `build/dev`.

```powershell
.\build\dev\Debug\netwatch6.exe --simulate --once
```

Linux/macOS:

```bash
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
./build/dev/netwatch6 --simulate --once
```

Der Lauf erzeugt:

- `data/measurements.csv` – vollständige Messhistorie,
- `dashboard/index.html` – aktuelle Übersicht und berechnete Verfügbarkeit,
- `logs/netwatch6.log` – Betriebsprotokoll.

Das Dashboard kann direkt im Browser geöffnet werden. Es lädt keine externen Ressourcen.

Mit `--status-json dashboard/status.json` schreibt NetWatch6 zusätzlich den letzten vollständigen Messzyklus als JSON. Die Datei enthält Schemaversion, UTC-Zeitstempel, Simulationskennzeichen und Messwerte der Geräte. Speichere die Eingabe-CSV im UTF-8-Format. Die separate GitLab-Demo stellt HTML und JSON vorübergehend über HTTP auf der lokalen Loopback-Adresse bereit und überprüft beide Ausgaben. [CI/CD-Dokumentation](docs/07_cicd_pipeline.md)

## CMD-Demo mit Beispieldaten

ZIP entpacken, die Eingabeaufforderung im Ordner **NetWatch6** öffnen und den folgenden Befehl ausführen:

```cmd
demo-cmd.cmd
```

Die Demo verwendet CMD-Bordmittel und einen vorbereiteten Beispieldatensatz unter `demo-fixtures/`. Seine sechs Geräte und Serverwerte stammen aus der NetWatch6-Beispielkonfiguration. Die Latenzen entsprechen dem C++-Simulationsmodell. Die Eingabeaufforderung zeigt den Status und die Antwortzeit je Gerät. Pro Start entsteht ein neuer Ordner unter `demo-cmd/` mit:

- `measurements.csv` für alle Messzeilen mit Simulationskennzeichen
- `status.json` für die Gerätewerte als JSON
- `dashboard.html` zum Offline-Öffnen und Ausprobieren der Szenarien
- `netwatch6-demo.log` für das Ablaufprotokoll

CSV und JSON enthalten den vorbereiteten Basiszyklus. In `dashboard.html` können zusätzlich WAN-Ausfall und Serverlast im Browser durchgespielt werden. Die Demo startet weder das C++-Programm noch PowerShell und misst keine aktuellen Netzwerkdaten.

## Reales IPv6-Netz prüfen

Die Beispieladressen liegen im Dokumentationsbereich `2001:db8::/32` und sind im öffentlichen Netz absichtlich nicht erreichbar. Vor einem realen Lauf müssen die Adressen in `config/devices.csv` zu einem erreichbaren IPv6-Labornetz passen.

```powershell
.\build\dev\Debug\netwatch6.exe --once --timeout-ms 2000
```

NetWatch6 nutzt das Betriebssystemprogramm `ping` beziehungsweise `PING.EXE`. Die IPv6-Adresse wird vor dem Prozessstart binär geprüft und als einzelnes Argument übergeben. Ein fehlendes oder lokal fehlerhaftes Ping-Werkzeug ergibt `UNKNOWN`, nicht fälschlich `OFFLINE`.

Packet Tracer ist die LF9-Planungs- und Simulationsumgebung. Ein normales Hostprogramm kann Packet-Tracer-Geräte in der Regel nicht direkt pingen. Für die Vorführung daher entweder `--simulate` verwenden oder das gleiche Adresskonzept in einem realen beziehungsweise virtualisierten IPv6-Labornetz aufbauen.

## Raspberry-Pi-Modus

Ein optionaler C++-Build liest echte CPU-, RAM- und Root-Dateisystemwerte von Prometheus Node Exporter auf den angegebenen Raspberry Pis. Der Modus verwendet IPv6 und schreibt Dashboard, CSV, JSON und Log separat. Die [Anleitung für das Pi-Labor](docs/10_raspberry_pi.md) enthält Einrichtung, Build und Start. Der bisherige Standardbuild und die Offline-Demos bleiben separat verfügbar.

## Konfiguration

`config/devices.csv`:

```csv
name,ipv6,location,role,enabled
Server-Berlin,2001:db8:8:3030::10,Berlin,Server VLAN 30,true
```

Pflichtfelder:

| Feld | Bedeutung |
|---|---|
| `name` | eindeutiger Anzeigename und Schlüssel für Metriken |
| `ipv6` | IPv6-Literal, bei Link-Local optional mit Scope wie `%Ethernet` |
| `location` | Standort |
| `role` | frei beschreibbare Gerätefunktion |
| `enabled` | `true/false`, `1/0`, `yes/no` oder `ja/nein` |

`config/server_metrics.csv` ist die zweite Datenquelle:

```csv
device,cpu_percent,memory_percent,disk_percent
Server-Berlin,31.5,54.2,42.0
```

Alle Prozentwerte müssen endlich sein und zwischen 0 und 100 liegen. Fehlt nur die optionale Standarddatei, läuft die Netzwerküberwachung ohne Servermetriken weiter. Ein ausdrücklich mit `--metrics` angegebener, aber fehlender Pfad sowie Metriken für unbekannte Gerätenamen gelten als Konfigurationsfehler.

## Statusregeln

| Status | Regel |
|---|---|
| `UNKNOWN` | lokale Infrastrukturstörung, etwa fehlendes Ping-Werkzeug |
| `OFFLINE` | Ziel antwortet nicht oder Messung läuft in einen Timeout |
| `CRITICAL` | erreichbar, aber Latenz ≥ 500 ms oder mindestens eine Metrik ≥ 95 % |
| `WARNING` | erreichbar, aber Latenz ≥ 150 ms oder mindestens eine Metrik ≥ 80 % |
| `HEALTHY` | erreichbar und unter allen Grenzwerten |

Die Grenzwerte sind in der aktuellen Prototypversion bewusst fest im fachlichen Kern definiert. Konfigurierbare Schwellwerte stehen im Backlog.

## Kommandozeile

```text
netwatch6 [Optionen]
  --devices DATEI       Geräteliste
  --metrics DATEI       optionale Servermetriken
  --csv DATEI           CSV-Speicher auswählen
  --sqlite DATEI        SQLite-Speicher auswählen, falls eingebaut
  --dashboard DATEI     Ziel des HTML-Dashboards
  --no-dashboard        Dashboard deaktivieren
  --status-json DATEI   letzten vollständigen Zyklus als JSON schreiben
  --log DATEI           Logdatei
  --timeout-ms N        Ping-Zeitlimit (1 bis 60000 ms)
  --once                genau einen Zyklus
  --interval N          Zyklus alle N Sekunden; ohne --iterations dauerhaft
  --iterations N        Anzahl Zyklen, 0 bedeutet dauerhaft
  --jobs N              maximale Anzahl paralleler Prüfungen (1 bis 128)
  --simulate            keine echten Pings senden
  --version             Version und SQLite-Verfügbarkeit
  --help                Hilfe
```

Rückgabecodes: `0` erfolgreicher Lauf, `2` ungültige CLI-/Optionskombination, `3` sonstiger Laufzeit- oder Dateifehler und `4` kein einziger operativ ausführbarer Probe-Zyklus (zum Beispiel fehlendes Ping-Werkzeug bei allen Zielen). Ein vollständiger Infrastrukturfehler wird zusätzlich als `ERROR` protokolliert.

Beispiel für vier simulierte Zyklen im Abstand von zehn Sekunden:

```powershell
.\build\dev\Debug\netwatch6.exe --simulate --interval 10 --iterations 4
```

## Zentrale Speicherung in MariaDB

Ein Linux-Monitorserver kann Raspberry Pis und weitere Linux-Server mit Node Exporter über IPv6 abfragen. NetWatch6 schreibt den Messverlauf in CSV. Der optionale C++-Importer `netwatch6-mariadb` übernimmt ihn per Unix-Socket in die lokale MariaDB. Schema, getrennte Datenbankrollen, Auswertungen und der Laborablauf sind in der [MariaDB-Anleitung](docs/11_mariadb_netzwerkspeicherung.md) beschrieben.

## Live-Leistungsansicht

Die Ansicht zeigt die neuesten echten Messwerte aus MariaDB und zeichnet die Verläufe von CPU, RAM, Datenträgerbelegung und Antwortzeit. Öffnet im Browser die Adresse des MariaDB-Pi auf Port 8086. Die HTML-Datei kann lokal als Vorschau mit Beispieldaten geöffnet werden.

Die [Betriebsdokumentation](docs/12_betrieb_und_leistungsansicht.md) erklärt Datenweg, Einrichtung, Bedienung und Fehlersuche. Die [MariaDB-Anleitung](docs/11_mariadb_netzwerkspeicherung.md) beschreibt Schema und Import.


## SQLite optional aktivieren

Unter Debian/Ubuntu genügt vor dem Konfigurieren typischerweise das Entwicklungspaket `libsqlite3-dev`. Unter Windows kann SQLite beispielsweise über vcpkg bereitgestellt und dessen CMake-Toolchain verwendet werden. CMake erkennt SQLite mit `find_package(SQLite3)` automatisch.

```powershell
cmake -S . -B build/sqlite -DNETWATCH6_WITH_SQLITE=ON
cmake --build build/sqlite --config Release
.\build\sqlite\Release\netwatch6.exe --simulate --once --sqlite data/netwatch6.db
```

Ist SQLite nicht vorhanden, bleibt der Build absichtlich erfolgreich und CSV voll funktionsfähig. Die Auswahl `--sqlite` liefert dann eine klare Fehlermeldung.

## Automatisierte Tests

Die Tests verwenden einen kleinen, dependency-freien Testläufer. Ist SQLite beim Build aktiv, wird automatisch zusätzlich ein SQLite-Roundtrip samt Verfügbarkeitsaggregation geprüft. Abgedeckt sind unter anderem:

1. gültige und manipulierte IPv6-Literale,
2. CSV-Quoting und Roundtrip,
3. Geräte- und Metrikvalidierung,
4. deutsche und englische Ping-Latenzausgaben,
5. sämtliche fachlichen Statuspfade,
6. reproduzierbare Simulation,
7. CSV-Persistenz und einmaliger Header,
8. HTML-Escaping gegen eingeschleuste Markup-Texte,
9. ein vollständiger Anwendungszyklus mit beiden Datenquellen,
10. UTC-Zeitstempel-Roundtrip.

```powershell
ctest --preset dev
```

## Projektstruktur

```text
NetWatch6/
├── config/                 Beispiel-Geräte und -Metriken
├── docs/                   LF8/LF9-Ausarbeitung und Diagramme
├── include/netwatch6/      öffentliche C++-Schnittstellen
├── src/                    Implementierung und CLI
├── tests/                  automatisierte Tests
├── packet_tracer/          importierte Cisco-Konfigurationen und Prüfprotokoll
├── NetWatch6-IPv6.pkt      simulierter IPv6-Laboraufbau
├── .github/workflows/      GitHub Actions
├── .gitlab-ci.yml          GitLab CI/CD
├── Dockerfile              reproduzierbares Container-Build
├── CMakeLists.txt
└── CMakePresets.json
```

Der Einstieg in die Ausarbeitung ist [docs/01_projektvision_und_backlog.md](docs/01_projektvision_und_backlog.md). Die konkrete Softwarearchitektur steht in [docs/02_architektur_uml.md](docs/02_architektur_uml.md), der LF9-Adress- und Konfigurationsplan in [docs/06_lf9_ipv6_plan.md](docs/06_lf9_ipv6_plan.md). Die vollständige Anforderungsmatrix und Abgabecheckliste liegt in [docs/08_anforderungsmatrix_und_abgabecheckliste.md](docs/08_anforderungsmatrix_und_abgabecheckliste.md); der ehrlich abgegrenzte lokale Prüfstand ist in [docs/09_lokaler_pruefnachweis.md](docs/09_lokaler_pruefnachweis.md) festgehalten.

Das konkrete, lokal teilbare Aufgabenboard liegt in [BOARD.md](BOARD.md). Die echte Packet-Tracer-Datei steht unter [NetWatch6-IPv6.pkt](NetWatch6-IPv6.pkt); Portmatrix, Gerätekonfigurationen und tatsächlich ausgeführte Pingtests sind in [packet_tracer/README.md](packet_tracer/README.md) dokumentiert.

## Bewusste Grenzen des Prototyps

- Servermetriken sind ein CSV-Snapshot und noch kein Agent oder Prometheus-Adapter.
- NetWatch6 erzeugt HTML und optional JSON. Der HTTP-Server der lokalen Demo wird separat gestartet.
- Es gibt noch keine Benachrichtigungen oder Benutzerverwaltung.
- Aktive Geräte werden in parallelen, über `--jobs` begrenzten Batches verarbeitet; ein langlebiger Thread-Pool wäre erst für sehr große Installationen nötig.
- Die Software konfiguriert Router und Switches nicht und speichert keine Zugangsdaten.
- Die konkreten Cisco-Interfaces sind im Packet-Tracer-Aufbau angepasst; SSH, Banner und ausschließlich fürs Labor gewählte Secrets sind darin noch nicht eingerichtet und separat abzunehmen.

## Lizenz

Der selbst erstellte Projektcode steht unter der MIT-Lizenz. Lizenzen externer Werkzeuge wie Cisco Packet Tracer, Visual Studio, GitHub oder GitLab werden dadurch nicht verändert.
