# NetWatch6 – Anforderungsmatrix und Abgabecheckliste

## 1. Zweck und Statuslegende

Diese Matrix ordnet die Anforderungen aus LF8 und LF9 konkreten Projektartefakten zu. Sie unterscheidet bewusst zwischen vorhandenem Quellcode, vorbereiteter Dokumentation und Nachweisen, die nur im Team, in einer CI-Plattform oder in Cisco Packet Tracer erbracht werden können.

| Status | Bedeutung |
|---|---|
| **Implementiert** | Im C++-Projekt vorhanden; automatisiert prüfbar oder unmittelbar ausführbar. |
| **In Packet Tracer umgesetzt** | In der `.pkt` konfiguriert; die jeweils genannten Einzel- oder Sicherheitsnachweise können trotzdem noch offen sein. |
| **Dokumentiert** | Konzept, Vorlage oder Konfigurationsvorschlag liegt vor; die reale Durchführung ist damit noch nicht bewiesen. |
| **Extern auszuführen** | Benötigt Teamdaten, Remote-Repository, Packet Tracer, echte/virtuelle Netzgeräte oder Freigabe durch die Lehrkraft. |
| **Ausstehend** | Weder als fertige Funktion noch als vollständiger Nachweis vorhanden. |

Ein Eintrag „Dokumentiert“ darf bei der Abgabe nicht als praktisch umgesetzt ausgegeben werden. Das ClickUp-Board ist angelegt. Die Zuständigkeiten und die Moodle-Freigabe stehen noch aus. Ergebnisse der CI stehen im GitHub-Actions-Protokoll. Nach Auskunft des Teams genügt für CI in dieser Berufsschulaufgabe ein theoretisch funktionsfähiges Konzept; ein echter Remote-Lauf ist daher **kein offener Pflichtnachweis**. Die Packet-Tracer-Topologie ist inzwischen als echte `.pkt` vorhanden; vier IPv6-Pingreihen wurden erfolgreich geprüft. Sicherheits- und vollständige Gerätestatusnachweise bleiben separat offen.

## 2. LF8 – Softwareprodukt und Datenverarbeitung

| ID | Priorität | Anforderung | Status | Nachweis / Artefakt | Noch zu tun |
|---|---|---|---|---|---|
| LF8-SW-01 | Must | Produktvision und priorisiertes Backlog erstellen | **Dokumentiert** | `docs/01_projektvision_und_backlog.md`, besonders Abschnitte 2, 9 und 10 | Backlog mit Lehrkraft/Team abstimmen und echte Verantwortliche ergänzen. |
| LF8-SW-02 | Must | Mindestens eine Datenquelle einlesen | **Implementiert** | `config/devices.csv`; `src/config_loader.cpp` (`loadDevices`) | Für die Vorführung projektbezogene Zielgeräte eintragen. |
| LF8-SW-03 | Must | Daten verarbeiten und interpretieren | **Implementiert** | `src/application.cpp`; `src/measurement.cpp` (`evaluateHealth`); Statusregeln in `README.md` | Schwellenwerte fachlich begründen beziehungsweise bei Bedarf anpassen. |
| LF8-SW-04 | Must | Ergebnisse in Logdatei oder Datenbank ablegen | **Implementiert** | CSV: `src/measurement_store.cpp`; optional SQLite: `src/sqlite_measurement_store.cpp`; Log: `src/logger.cpp` | Einen echten Lauf als Abgabenachweis protokollieren. |
| LF8-SW-05 | Must | Gut lesbarer, strukturierter Quellcode | **Implementiert** | Öffentliche Schnittstellen unter `include/netwatch6/`, Implementierung unter `src/`, Format-/Analysekonfiguration `.clang-format` und `.clang-tidy` | Reviewnachweis mit Name, Datum und Befunden ergänzen. |
| LF8-SW-06 | Must | Klassen- und Verteilungsdiagramm | **Dokumentiert** | `docs/02_architektur_uml.md`, Abschnitte 5 und 10 | Mermaid-Diagramme vor Abgabe rendern oder im geeigneten Viewer prüfen. |
| LF8-SW-07 | Must | Mindestens ein automatisierter Test | **Implementiert** | `tests/test_main.cpp`; CTest-Registrierung in `CMakeLists.txt` | Aktuellen Testlauf speichern. |
| LF8-SW-08 | Should | Mehr als eine Datenquelle miteinander verknüpfen | **Implementiert** | `config/devices.csv` plus `config/server_metrics.csv`; Zusammenführung in `src/application.cpp` | Beispieldaten durch plausible Mess-/Importdaten ersetzen, falls gefordert. |
| LF8-SW-09 | Should | Ergebnisse verständlich visualisieren | **Implementiert** | Statisches HTML-Dashboard: `src/dashboard.cpp`; Ziel `dashboard/index.html` | Dashboard nach einem Abnahmelauf als Screenshot beilegen. |
| LF8-SW-10 | Should | Modularer Aufbau | **Implementiert** | Adapter `INetworkProbe` und `IMeasurementStore` in `include/netwatch6/`; Architektur in `docs/02_architektur_uml.md` | Keine Pflichtaktion; Modulgrenzen im Vortrag erläutern. |
| LF8-SW-11 | Should | Mindestens drei automatisierte Tests | **Implementiert** | Testinventar und Rückverfolgbarkeit in `docs/03_test_und_qualitaetskonzept.md`; Implementierung in `tests/test_main.cpp` | Testprotokoll der tatsächlich verwendeten Buildvariante sichern. |
| LF8-SW-12 | Could | Objektorientierte Umsetzung | **Implementiert** | Klassen/Interfaces in `include/netwatch6/`; UML in `docs/02_architektur_uml.md` | Im Fachgespräch an einem Adapteraustausch erklären. |
| LF8-SW-13 | Could | Datenbank als Persistenz einsetzen | **Implementiert, optional** | `SqliteMeasurementStore` in `src/sqlite_measurement_store.cpp`; Option `NETWATCH6_WITH_SQLITE` in `CMakeLists.txt` | SQLite-Build und bedingten SQLite-Test in der Abgabeumgebung ausführen. |
| LF8-SW-14 | Could | Mindestens fünf automatisierte Tests | **Implementiert** | `tests/test_main.cpp`; Ausführung über `ctest --output-on-failure` | Ergebnis mit Anzahl bestandener Tests dokumentieren; ohne SQLite und mit SQLite getrennt ausweisen. |
| LF8-SW-15 | Could | Daten in mehreren Medien bereitstellen | **HTML und JSON implementiert** | `--status-json`, `src/status_json.cpp`, lokale HTTP-Demo für beide Formate | Lauf der HTTP-Demo auf freigegebenem Runner belegen. |

## 3. LF8 – Build-, Test- und Bereitstellungskette

| ID | Priorität | Anforderung | Status | Nachweis / Artefakt | Noch zu tun |
|---|---|---|---|---|---|
| LF8-CI-01 | Must | Änderungen von der lokalen Entwicklung automatisiert in die CI-Testumgebung bringen | **GitHub-Push durchgeführt, CI-Übergabe konfiguriert** | Privates GitHub-Repository, Push-Trigger in den CI-Dateien und Sequenzdiagramm in `docs/07_cicd_pipeline.md` | Für die Vorstellung den Laufstatus in GitHub Actions erläutern. |
| LF8-CI-02 | Must | CI baut in einer Testumgebung | **Dokumentiert, theoretisch ausführbar** | `.github/workflows/ci.yml` und `.gitlab-ci.yml` | Runner, Trigger und Buildschritte erklären. Build-Ergebnisse stehen in GitHub Actions. |
| LF8-CI-03 | Must | Unit-Tests automatisch in CI ausführen | **Dokumentiert, theoretisch ausführbar** | `CMakeLists.txt`, `tests/test_main.cpp`, beide CI-Dateien | CTest-Schritt und erwartetes Ergebnis erläutern; lokale Tests gesondert nachweisen. |
| LF8-CI-04 | Must | Ablauf als Sequenzdiagramm darstellen | **Dokumentiert** | `docs/07_cicd_pipeline.md`, Abschnitt „Ablauf“ | Diagramm rendern und auf die tatsächlich verwendete Plattform zuschneiden. |
| LF8-CI-05 | Should | Mindestens drei zusätzliche Qualitätssicherungsmaßnahmen | **Konfiguriert** | Compilerwarnungen in CMake, Formatprüfung in GitHub Actions und statische Analyse in GitLab. Lokale Prüfergebnisse in `docs/09_lokaler_pruefnachweis.md`. | CI-Lauf bei Bedarf belegen. |
| LF8-CI-06 | Should | Integrationstests ausführen | **Implementiert** | Anwendungs-/Persistenz-/Dashboardtests in `tests/test_main.cpp`; Strategie in `docs/03_test_und_qualitaetskonzept.md` | Ergebnisse im Testbericht mit Plattform und Buildoptionen festhalten. |
| LF8-CI-07 | Could | Änderungen automatisch in eine Zielumgebung bringen | **Für befristete Demo konfiguriert** | GitLab-Kette `build → test → package → deploy_demo` auf dem Standardbranch | Derselbe Paketablauf ist auch im GitHub-CSV-Job konfiguriert. Ein GitLab-Lauf setzt ein GitLab-Projekt mit Runner voraus. |
| LF8-CI-08 | Could | Software in einer Produktionsumgebung bereitstellen | **Befristete Demo auf GitHub geprüft** | Separater Demo-Job installiert aus dem Paket und startet die Anwendung im Runner. Drei HTTP-Prüfungen erfolgreich in GitHub-Lauf Nr. 2. | Demo-Artefakt in der Vorführung zeigen. Der GitLab-Job nutzt dasselbe Skript. |
| LF8-CI-09 | Could | Produktionsumgebung überwachen | **Demo-Monitoring implementiert** | `scripts/monitor-demo.py` prüft wiederholt HTTP, Aktualität des JSON-Status und HTML-Dashboard. | Das Demo-Artefakt enthält `health.jsonl` mit drei frischen Messzyklen bei erfolgreichem Lauf. |

## 4. LF8 – Projektorganisation und Vorgehensmodell

| ID | Priorität | Anforderung | Status | Nachweis / Artefakt | Noch zu tun |
|---|---|---|---|---|---|
| LF8-PM-01 | Must | Rollen und Verantwortlichkeiten dokumentieren | **Teilweise erfüllt** | Kimi, Linus und Julius sind eingetragen. Rollen sind fachlich beschrieben. | Das Team arbeitet ohne feste Scrum-Rollen. Die formale Rollenverteilung des Aufgabenblatts bleibt offen. |
| LF8-PM-02 | Must | Aufgaben priorisieren, terminieren und zuweisen | **Wochenplan vorbereitet** | `BOARD.md` enthält Prioritäten, Fälligkeiten und Namensvorschläge bis zum 17.12.2026. | Zuständigkeitsvorschläge im Team bestätigen. Vergangene Sprints sind unbelegt. |
| LF8-PM-03 | Must | Board mit dem Lehrerteam teilen | **Lokales Board vorbereitet** | `BOARD.md` ist für Moodle vorgesehen. | Zugriff für das Lehrerteam und Moodle-Abgabebestätigung stehen aus. |
| LF8-PM-04 | Should | Ergebnisse der Retrospektiven dokumentieren | **Technischer Rückblick vorhanden** | `docs/04_scrum_und_retrospektiven.md`, Abschnitt 8. | Gemeinsame Team-Retrospektive und deren Ergebnis fehlen. |
| LF8-PM-05 | Should | Verwendete Planungsmethode bzw. Werkzeug bewerten | **Git-Ablauf und Nutzen beschrieben** | `docs/04_scrum_und_retrospektiven.md`, Abschnitt 5. | Tatsächliche Teamnutzung und gemeinsames Urteil sind offen. |
| LF8-PM-06 | Could | Erweiterte fachliche Rollen beschreiben | **Dokumentiert** | Netzwerk, QA und Dokumentation in `docs/04_scrum_und_retrospektiven.md`, Abschnitt 2. | — |
| LF8-PM-07 | Could | Scrum mit traditionellen Modellen vergleichen | **Dokumentiert** | Vergleich mit Wasserfall und V-Modell in `docs/04_scrum_und_retrospektiven.md`, Abschnitt 9. | — |

## 5. LF8 – Open Source, proprietäre Lösungen und Lock-in

| ID | Priorität | Anforderung | Status | Nachweis / Artefakt | Noch zu tun |
|---|---|---|---|---|---|
| LF8-OS-01 | Must | Open Source und proprietäre Software vergleichen | **Dokumentiert** | `docs/05_open_source_vs_closed_source.md`, Abschnitte 2 bis 5 | Eingesetzte Versionen und deren Lizenztexte vor Veröffentlichung prüfen. |
| LF8-OS-02 | Must | Infrastruktur und Lock-in-Risiken bewerten | **Dokumentiert** | `docs/05_open_source_vs_closed_source.md`, Abschnitte 5 bis 7 | Tatsächlich gewählte Git-/CI-/Packet-Tracer-Plattform in der Bewertung markieren. |
| LF8-OS-03 | Should | Umgang mit künftigen Abhängigkeiten diskutieren | **Dokumentiert** | Auswahlkriterien, Gegenmaßnahmen und Empfehlung in `docs/05_open_source_vs_closed_source.md`, Abschnitte 6 bis 9 | — |
| LF8-OS-04 | Should | Unternehmensentscheidung bewusst und nachvollziehbar treffen | **Dokumentiert** | Bewertungs- und Empfehlungsteil in `docs/05_open_source_vs_closed_source.md` | Entscheidung durch Team/„Unternehmen“ formell bestätigen und datieren. |
| LF8-OS-05 | Could | Gesellschaftliche Folgen proprietärer Software und Handlungsmöglichkeiten erläutern | **Dokumentiert** | `docs/05_open_source_vs_closed_source.md`, Abschnitt 10 mit Maßnahmen für Firmen, Staat und Haushalte. | — |

## 6. LF9 – IPv6-Netzplanung und Gerätesicherheit

Die LF9-Planung wurde am 30.09.2026 in einer echten Packet-Tracer-Datei teilweise praktisch umgesetzt. `NetWatch6-IPv6.pkt` sowie `packet_tracer/README.md` und die neun `.cfg`-Dateien belegen den konkreten Laboraufbau. Vier Pingreihen zeigen IPv6-Konnektivität; nicht ausgeführte SSH- und Show-Prüfungen werden unten ausdrücklich getrennt.

| ID | Anforderung | Status | Nachweis / Artefakt | Noch zu tun |
|---|---|---|---|---|
| LF9-01 | Reines IPv6-Netz für Hamburg, Lübeck, Berlin und München planen | **In Packet Tracer umgesetzt; IPv4-Freiheit noch formal prüfen** | `NetWatch6-IPv6.pkt`, `packet_tracer/README.md` | Endgültigen Gerätecheck auf IPv4-Adressen protokollieren. |
| LF9-02 | Globale Standortnetze aus `2001:db8::/32` ableiten | **In Packet Tracer umgesetzt** | Präfixkonzept in `docs/06_lf9_ipv6_plan.md`, tatsächliche Adressen in `packet_tracer/README.md` | Dokumentationspräfix nicht produktiv verwenden. |
| LF9-03 | ULA-Adressen für Transportstrecken verwenden | **In Packet Tracer umgesetzt; Nachbarschaftspings offen** | `R-*.cfg`, `SW-WAN.cfg`; vier erfolgreiche Ende-zu-Ende-Pingreihen | Direkte ULA-Next-Hop-Pings und `show ipv6 interface brief` sichern. |
| LF9-04 | Hamburg und Lübeck mit mindestens zwei VLANs ausstatten | **In Packet Tracer umgesetzt; Show-Nachweis offen** | HH: 10/20/40, HL: 10/20; `SW-HH.cfg`, `SW-HL.cfg`, `NetWatch6-IPv6.pkt` | `show vlan brief` und `show interfaces trunk` sichern. |
| LF9-05 | Berlin und München mit mindestens einem Server-VLAN ausstatten | **In Packet Tracer umgesetzt; Dienste offen** | Je VLAN 30 und ein Server; Ping von PC-HH zu beiden Servern 4/4 | Geforderte Serverdienste, falls nötig, aktivieren und separat testen. |
| LF9-06 | Router und Switches unter Packet-Tracer-Einschränkungen passend einsetzen | **In Packet Tracer umgesetzt** | Vier Cisco 2911 und fünf 2960-24TT; echte Portmatrix in `packet_tracer/README.md` | `show`-Ausgaben als Abnahmebeleg ergänzen. |
| LF9-07 | Statische IPv6-Routen zwischen den Standorten konfigurieren | **In Packet Tracer umgesetzt; Tabellenexport offen** | `R-*.cfg`; erfolgreiche Pings HH→HL/B/M | `show ipv6 route` für alle vier Router sichern. |
| LF9-08 | Clients und Server statisch adressieren | **In Packet Tracer umgesetzt** | Drei PCs, zwei Server; Adressen/Gateways in `packet_tracer/README.md` und `.pkt` | Einstellungen bei finaler Abnahme noch einmal kontrollieren. |
| LF9-09 | Banner, Passwörter und ausschließlich SSH für Administration absichern | **Dokumentiert** | Sicherheitscheckliste und IOS-nahe Vorlage in `docs/06_lf9_ipv6_plan.md`, Abschnitt 9 | Eigene Secrets außerhalb des Repositories setzen, SSHv2 testen, Telnet sperren und negativen Zugriffstest belegen. |
| LF9-10 | Konnektivität und Sicherheitskonfiguration systematisch abnehmen | **Teilweise praktisch geprüft** | Vier IPv6-Pingreihen mit 4/4 Antworten; `packet_tracer/README.md` | Show-Ausgaben/Screenshots sowie SSH-/Telnet-Tests ergänzen. |
| LF9-11 | Netzwerkziele mit der C++-Überwachung verbinden | **Implementiert für konfigurierte Ziele** | Ziele in `config/devices.csv`; IPv6-Prüfung in `src/network_probe.cpp`; Orchestrierung in `src/application.cpp` | Aus Packet Tracer nicht direkt erreichbar: Simulation vorführen oder ein echtes/virtuelles IPv6-Labornetz bereitstellen. |

## 7. Rückverfolgbarkeit der wichtigsten Nachweise

| Nachweisart | Primärer Ort | Ergänzender Ort |
|---|---|---|
| Bedienung, Build und Demo | `README.md` | `scripts/build-and-test.ps1`, `scripts/build-and-test.sh`, `scripts/run-demo.ps1`, `scripts/run-demo.sh` |
| C++-Implementierung | `include/netwatch6/`, `src/` | `CMakeLists.txt`, `CMakePresets.json` |
| Testfälle und Teststrategie | `tests/test_main.cpp` | `docs/03_test_und_qualitaetskonzept.md` |
| Vision, Scope und Backlog | `docs/01_projektvision_und_backlog.md` | `docs/04_scrum_und_retrospektiven.md` |
| Architektur und UML | `docs/02_architektur_uml.md` | `docs/07_cicd_pipeline.md` |
| CI/CD und Paketierung | `.github/workflows/ci.yml`, `.gitlab-ci.yml` | `Dockerfile`, `docs/07_cicd_pipeline.md` |
| IPv6-/Cisco-Planung und Labor | `docs/06_lf9_ipv6_plan.md` | `NetWatch6-IPv6.pkt`, `packet_tracer/README.md`, `config/devices.csv` |
| Lizenz- und Lock-in-Analyse | `docs/05_open_source_vs_closed_source.md` | `LICENSE` |

## 8. Ehrliche Abgabecheckliste

### 8.1 Technischer Stand prüfen

- [ ] Projekt in einem frischen Ordner mit einer dokumentierten C++17-Toolchain konfigurieren und bauen.
- [ ] CSV-Kern explizit mit `NETWATCH6_WITH_SQLITE=OFF` bauen und alle Tests ausführen.
- [ ] SQLite-Variante mit `NETWATCH6_WITH_SQLITE=ON` bauen und den zusätzlichen SQLite-Test ausführen.
- [ ] Testausgaben mit Datum, Betriebssystem, Compiler, CMake-Version und Buildoptionen sichern.
- [ ] `netwatch6 --simulate --once` ausführen; Log, CSV/SQLite und `dashboard/index.html` kontrollieren.
- [ ] Ungültige Konfiguration als Negativtest zeigen, ohne sensible Daten in Screenshots aufzunehmen.
- [ ] Für einen realen IPv6-Lauf Berechtigungen und Erreichbarkeit prüfen; andernfalls klar „Simulation“ beschriften.

### 8.2 Repository und CI theoretisch erläutern

- [x] Aktuellen Arbeitsstand lokal in Git festhalten.
- [ ] Push und Merge mit den vorbereiteten CI-Triggern erläutern.
- [ ] An einer der vorbereiteten CI-Dateien Trigger, Runner, CMake-Build und CTest nachvollziehbar erklären.
- [ ] Im Vortrag klar zwischen lokal geprüft und nur für Remote-CI vorbereitet unterscheiden. Ein tatsächlicher Remote-Lauf wird nach Nutzerangabe von der Berufsschule nicht verlangt.
- [ ] Paket-/Containererzeugung nur als Möglichkeit darstellen, sofern kein tatsächlicher Buildbeleg vorliegt.
- [ ] Keine Tokens, Passwörter, privaten Schlüssel, echten internen Adressen oder personenbezogenen Logdaten veröffentlichen.

### 8.3 LF9 in Packet Tracer fertigstellen

- [x] `.pkt`-Datei mit allen vier Standorten erstellen und eindeutig benennen.
- [x] Router-/Switchmodelle, reale Interface-Namen und Portbelegung nachziehen; beim Ethernet-WAN gibt es keine DCE-Seite.
- [x] VLANs, Trunks, statische Endgeräteadressen, ULA-Transportnetze und statische Routen konfigurieren.
- [ ] SSHv2, lokale Benutzer, Passwortschutz, Banner und Telnet-Sperre einrichten; nur Demo-Secrets verwenden.
- [ ] Positive und negative Tests vervollständigen: Fremd-VLAN und andere Standorte/Server antworten bereits auf IPv6-Ping; lokale Gateways, SSH und abgewiesenes Telnet/SSH fehlen noch.
- [ ] `show`-Ausgaben und Screenshots mit dem Abnahmeplan verknüpfen.
- [ ] `config/devices.csv` auf die tatsächlich verwendeten IPv6-Adressen aktualisieren.
- [ ] Im Bericht ausdrücklich erklären, dass Packet-Tracer-Geräte normalerweise nicht direkt vom Hostprogramm erreichbar sind.

### 8.4 Team- und Projektnachweise personalisieren

- [ ] Alle Platzhalter wie `<NAME>`, `<DATUM>` und `<TEXT>` suchen und ersetzen oder begründet entfernen.
- [x] Teamnamen und bestätigten Abgabetermin 17.12.2026 eintragen.
- [ ] Vorgeschlagene Aufgabenverantwortung im Team bestätigen. Feste Scrum-Rollen bleiben nach Teamauskunft unbesetzt.
- [ ] Board für Lehrkraft/Team freigeben und einen lesbaren Export/Screenshot sichern.
- [ ] Mindestens eine ausgefüllte Retrospektive mit überprüfbarer Maßnahme abgeben.
- [ ] Soll-Ist-Vergleich der Schätzung sowie ein kurzes Fazit zur Wahl von Scrum ergänzen.
- [ ] Status in dieser Matrix nach der praktischen Umsetzung aktualisieren; „Dokumentiert“ erst mit Beleg auf „Implementiert“ ändern.

### 8.5 Recht, Sicherheit und finale Abgabe

- [ ] Versionen und Lizenzen aller tatsächlich eingesetzten Drittwerkzeuge prüfen; Cisco Packet Tracer nicht als Open Source bezeichnen.
- [ ] Entscheidung zur Veröffentlichung des eigenen MIT-lizenzierten Codes durch alle Berechtigten bestätigen.
- [ ] Abhängigkeiten, Lock-in-Entscheidung und gegebenenfalls gesellschaftliches Fazit vervollständigen.
- [ ] Abgabeordner auf Geheimnisse, persönliche Daten, absolute lokale Pfade, temporäre Dateien und Buildartefakte prüfen.
- [ ] Nur reproduzierbare Quellen, Konfigurationen, Dokumentation und geforderte Nachweise abgeben; Buildordner bei Bedarf weglassen.
- [ ] README-Schnellstart auf einem zweiten Rechner oder in einer frischen VM gegenprüfen.
- [ ] Abschließend eine kurze Vorführung vorbereiten: Architektur → Simulation → Testlauf → Dashboard → IPv6-Plan/Packet Tracer → Grenzen und offene Punkte.

## 9. Derzeit offene Abgabenachweise auf einen Blick

Im Teamprozess fehlen die formale Scrum-Rollenverteilung, die Bestätigung der vorgeschlagenen Aufgabenverantwortung, die Freigabe des Boards in Moodle und ein gemeinsamer Retro- oder Planungsnachweis. Der lokale C++-Testlauf bleibt wegen der Windows-Ausführungssperre offen. Der GitLab-Job benötigt ein eigenes Projekt mit Runner. Der aktuelle GitHub-CI-Stand ist in `docs/09_lokaler_pruefnachweis.md` verlinkt. Laut Nutzer genügt für die Abgabe die theoretisch ausführbare CI. Die LF9-Sicherheits- und Gerätenachweise stehen separat in Abschnitt 6.
