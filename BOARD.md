# NetWatch6 – lokales Aufgabenboard

Stand **30.11.2026**. Team **Kimi, Linus und Julius**. Bestätigter Abgabetermin **17.12.2026**. Diese Fassung liegt lokal und ist zur Abgabe in Moodle vorgesehen. Das Team arbeitet ohne feste Scrum-Rollen.

Workflow: **Product Backlog → Ready → In Arbeit → Review → Test/Abnahme → Done**. Blockaden stehen separat. Eine Karte wird erst nach einem tatsächlichen Nachweis nach „Done“ verschoben.

## Blockiert

| ID | Priorität | Karte | Zuständige Rolle | Blockade / nächster Schritt | Nachweis für „Done“ |
|---|---|---|---|---|---|
| BOARD-01 | P1 | Board für das Lehrerteam freigeben | Team | Die lokale Fassung ist zur Abgabe vorbereitet. Moodle-Kurs und Abgabeort folgen. | Das Lehrerteam kann die hochgeladene Fassung öffnen. |

## Wochenplanung bis zur Abgabe

Die Zuständigkeiten sind Vorschläge für einzelne Aufgaben. Kimi, Linus und Julius bestätigen oder ändern sie gemeinsam. Frühere Sprintdaten sind im Projektstand nicht belegt.

| Woche | ID | Prio | Aufgabe | Vorschlag | Fällig | Ergebnis |
|---|---|---|---|---|---|---|
| 30.11.–06.12. | TEAM-03 | P1 | Karten und Zuständigkeiten abstimmen, Arbeitsstand in Git nachvollziehen | Kimi | 06.12.2026 | Bestätigte Karten mit Namen und Terminen |
| 30.11.–06.12. | CI-01 | P1 | Commit, Testumgebung und Pipeline anhand des Diagramms erklären | Linus | 06.12.2026 | Erläuterung für die Demo |
| 07.–13.12. | QA-01 | P1 | CTest und Simulationsdemo auf einer freigegebenen Umgebung prüfen, sofern verfügbar | Linus | 13.12.2026 | Testprotokoll oder dokumentierte Ausführungssperre |
| 07.–13.12. | PT-04 / PT-05 | P1 | Packet-Tracer-Sicherheits- und Geräteprüfungen vorbereiten | Julius | 13.12.2026 | Konfigurations- und Abnahmebelege, soweit verfügbar |
| 14.–17.12. | DEMO-01 | P2 | Bedienung, JSON-Status und Lock-in-Entscheidung für die Vorführung zusammenfassen | Julius | 16.12.2026 | Geprüfter Vorführablauf |
| 14.–17.12. | BOARD-01 | P1 | Board und Projektpaket für das Lehrerteam in Moodle abgeben | Kimi, Kontrolle durch das Team | 17.12.2026 | Moodle-Abgabebestätigung |

## Ready

| ID | Priorität | Karte | Zuständige Rolle | Nächster Schritt | Nachweis für „Done“ |
|---|---|---|---|---|---|
| PT-04 | P1 | SSH, Banner und lokale Laborkennwörter prüfen | Netzwerk / QA | Nach PT-03 IOS-Vorlagen mit eigenen ausschließlich für das Labor gedachten Secrets einsetzen. | SSH erfolgreich, Telnet abgewiesen, Banner sichtbar. |
| PT-05 | P1 | Packet-Tracer-Abnahme vervollständigen | QA | Vier erfolgreiche IPv6-Pingreihen sind in `packet_tracer/README.md` protokolliert; als Nächstes Show-Ausgaben, SSH-Positiv-/Negativtests und Screenshots sichern. | Vollständiges Prüfprotokoll gemäß `docs/06_lf9_ipv6_plan.md`. |
| QA-01 | P1 | Finalen C++-Testlauf nachweisen | C++ / QA | Projekt auf einem Rechner oder CI-Runner ausführen, der selbst gebaute Programme starten darf. | 11/11 CSV-Tests; bei SQLite-Build zusätzlich 12/12. |
| DEMO-01 | P2 | Simulationsdemo und Dashboard dokumentieren | C++ / Dokumentation | `README.md`-Schnellstart auf freigegebenem Rechner ausführen. | CSV, Log, Dashboard und kurzer Screenshot/Nachweis. |

## Review

| ID | Priorität | Karte | Zuständige Rolle | Prüfschritt |
|---|---|---|---|---|
| CI-01 | P1 | Theoretische CI-Pipeline erklären | C++ / QA | `.github/workflows/ci.yml`, `.gitlab-ci.yml` und `docs/07_cicd_pipeline.md` im Vortrag nachvollziehbar erklären; ein Remote-Lauf wird nach Aussage des Nutzers von der Berufsschule nicht verlangt. |
| PT-VORLAGE | P1 | Packet-Tracer-Bauplan und IOS-Vorlagen prüfen | Netzwerk / QA | Interface-Namen und unterstützte Befehle am gewählten Router-/Switchmodell prüfen. |

## Test/Abnahme

| ID | Priorität | Karte | Zuständige Rolle | Offener Nachweis |
|---|---|---|---|---|
| NW6-01–12 | P1 | C++-Kern, Persistenz, Dashboard und Dokumentation | C++ / QA | Strenger Compiler- und Linkcheck ist dokumentiert; aktueller ausführbarer Testlauf ist wegen lokaler Windows-Richtlinie noch offen (`docs/09_lokaler_pruefnachweis.md`). |
| PT-02 | P1 | VLANs, Trunks und Ports in `.pkt` konfiguriert | Netzwerk / QA | `show vlan brief` und `show interfaces trunk` für alle fünf Switches sichern. |
| PT-03 | P1 | IPv6-Adressen und statische Routen in `.pkt` konfiguriert | Netzwerk / QA | Vier Pingreihen erfolgreich; `show ipv6 interface brief` und `show ipv6 route` der vier Router noch sichern. |

## Done

| ID | Ergebnis | Nachweis |
|---|---|---|
| LF8-PLAN | Vision, priorisiertes Product Backlog, UML, Testkonzept, Scrum- und Lizenzanalyse erstellt | `docs/01_...` bis `docs/05_...` |
| LF9-PLAN | Adress-, VLAN-, ULA-, Routing- und SSH-Plan erstellt | `docs/06_lf9_ipv6_plan.md` |
| PT-01 | Echte `.pkt` mit vier Standorten, fünf Switches, drei PCs und zwei Servern erstellt und gespeichert | `NetWatch6-IPv6.pkt`, `packet_tracer/README.md` |
| PT-PING | Vier IPv6-Pingreihen von PC-HH zu Lübeck, Berlin, München und Monitoring mit je 4/4 Antworten | `packet_tracer/README.md` |
| CI-KONFIG | CI-Konfigurationen und Ablaufdiagramm als theoretisch ausführbares Konzept erstellt | `.github/workflows/ci.yml`, `.gitlab-ci.yml`, `docs/07_cicd_pipeline.md` |
| TEAM-01 | Teamnamen und bestätigte Abgabe dokumentiert | Kopf des Boards und `docs/04_scrum_und_retrospektiven.md` |
| LF8-OS | Gesellschaftliche Folgen und Maßnahmen ergänzt | `docs/05_open_source_vs_closed_source.md`, Abschnitt 10 |

## Pflege und Freigabe

1. Pro Arbeitseinheit Status, verantwortliche Person und konkreten Nachweis aktualisieren.
2. Karten mit offenem Test oder nur vorbereiteter Konfiguration nicht als erledigte praktische Umsetzung kennzeichnen.
3. Beim Teilen die aktuelle Datei hochladen oder in einem gemeinsam erreichbaren Repository ablegen. Eine lokale Datei allein erzeugt noch keinen Freigabelink.
4. Für eine Online-Tafel dieselben IDs und Status übernehmen; die Datei bleibt der lesbare Export für die Abgabe.

Der fachliche Kartenaufbau und die Definition of Done stehen in `docs/04_scrum_und_retrospektiven.md`. Die vollständige Anforderungsmatrix steht in `docs/08_anforderungsmatrix_und_abgabecheckliste.md`.
