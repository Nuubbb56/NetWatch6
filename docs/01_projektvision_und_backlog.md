# NetWatch6 – Projektvision und Product Backlog

## 1. Dokumentstatus

Diese Fassung beschreibt den tatsächlich implementierten Stand von NetWatch6 0.1.0. Zur eindeutigen Trennung werden Anforderungen mit einem Status versehen:

- **IST:** im vorhandenen C++-Projekt umgesetzt,
- **TEILWEISE:** Grundfunktion umgesetzt, Ausbau noch offen,
- **BACKLOG:** Zukunftswunsch, nicht Bestandteil des aktuellen Programms.

## 2. Vision

> Für Lernende und betreibende Personen kleiner IPv6-Labornetze ist NetWatch6 ein portables C++-Werkzeug, das konfigurierte Geräte wiederholbar prüft, optionale Servermetriken einbezieht und den Zustand in einer Messhistorie sowie einem statischen HTML-Dashboard nachvollziehbar macht. Anders als einzelne manuelle Ping-Aufrufe vereinheitlicht NetWatch6 Konfiguration, Bewertung, Speicherung und Darstellung, ohne einen Webserver oder eine Cloud-Plattform zu benötigen.

## 3. Ausgangsproblem

In einem IPv6-Netz mit mehreren Standorten und Geräten sind manuelle Prüfungen schwer vergleichbar:

- Zieladressen und Rollen stehen oft in getrennten Unterlagen.
- Einzelne Ping-Aufrufe liefern nur eine Momentaufnahme.
- CPU-, Arbeitsspeicher- und Datenträgerwerte fehlen in der Netzsicht.
- Messungen sind nachträglich nicht einheitlich auswertbar.
- Eine Demo soll auch ohne erreichbares Labornetz reproduzierbar sein.

NetWatch6 bündelt diese Schritte in einem ausführbaren Programm und legt die Ergebnisse standardmäßig als CSV ab.

## 4. Umgesetzter Produktumfang

### Eingaben

- `config/devices.csv` mit den Pflichtspalten `name,ipv6,location,role,enabled`,
- optional `config/server_metrics.csv` mit `device,cpu_percent,memory_percent,disk_percent`,
- IPv6-Validierung einschließlich adressierter Scope-Schreibweise wie `fe80::1%Ethernet-2`,
- case-insensitiv eindeutige Gerätenamen,
- Prozentwerte von 0 bis 100.

### Messung und Bewertung

- `SystemPingProbe` startet den betriebssystemeigenen IPv6-Ping als Kindprozess ohne Shell-Interpolation,
- `SimulationProbe` erzeugt aus Name und IPv6-Adresse reproduzierbare Demoergebnisse,
- aktive Geräte werden je Zyklus in über `--jobs` begrenzten `std::async`-Batches geprüft,
- `ProbeResult` enthält Erreichbarkeit, optionale Latenz, `ProbeError` und Detailtext,
- die reine Funktion `evaluateHealth` bewertet jeden aktuellen Messwert unabhängig von früheren Zyklen.

Die implementierten Statusregeln sind:

| Bedingung | `HealthStatus` |
|---|---|
| lokales Ping-Werkzeug fehlt oder interner Probe-Fehler | `UNKNOWN` |
| Gerät nicht erreichbar, zum Beispiel Timeout | `OFFLINE` |
| erreichbar und Latenz ≥ 500 ms oder mindestens eine Metrik ≥ 95 % | `CRITICAL` |
| erreichbar und Latenz ≥ 150 ms oder mindestens eine Metrik ≥ 80 % | `WARNING` |
| erreichbar und keine Schwelle überschritten | `HEALTHY` |

Es gibt derzeit **keine** Fehlerschwelle über mehrere Zyklen und **keinen** Zustandsautomaten. Ein Status ist immer die Klassifikation der aktuellen Messung.

### Ausgaben

- CSV-Historie ist der Standard (`data/measurements.csv`),
- SQLite ist optional verfügbar, wenn CMake SQLite3 beim Build findet,
- statisches HTML-Dashboard (`dashboard/index.html`) mit jüngstem Zyklus und Verfügbarkeitswert aus der Historie,
- Logdatei (`logs/netwatch6.log`),
- Exit-Code `0` bei erfolgreichem Lauf, `2` bei CLI-/Optionsfehlern, `3` bei sonstigem Ausführungsfehler und `4`, wenn in keinem abgeschlossenen Zyklus eine Probe operativ ausführbar war.

Das Dashboard ist eine erzeugte HTML-Datei mit automatischer Browseraktualisierung. `--status-json` erzeugt optional einen maschinenlesbaren Snapshot. Der Demo-Job liefert beide Dateien über einen separaten lokalen HTTP-Server aus.

## 5. Ziele und Erfolgskriterien

| Ziel | Nachweis im aktuellen Stand |
|---|---|
| IPv6-Ziele zentral verwalten | Gerätekonfiguration wird geladen, validiert und nach `enabled` gefiltert. |
| Reale und simulierte Prüfung ermöglichen | `SystemPingProbe` und `SimulationProbe` implementieren `INetworkProbe`. |
| Messwerte zusammenführen | Ping und optionale Servermetriken werden zu `Measurement` kombiniert. |
| Zustand einheitlich bewerten | Fünf dokumentierte `HealthStatus`-Werte und feste Grenzwerte. |
| Verlauf speichern | CSV standardmäßig; SQLite nur bei vorhandener Build-Unterstützung. |
| Ergebnis verständlich darstellen | statisches, HTML-escaped Dashboard und Logdatei. |
| Wiederholten Betrieb erlauben | `--once`, `--interval` und `--iterations`; `Ctrl+C` setzt ein Stoppsignal. |
| Grundqualität nachweisen | 11 automatisierte Tests im CSV-Build; ein 12. Test wird im SQLite-Build aktiviert. |

## 6. Nicht-Ziele der Version 0.1.0

- kein vollständiger Ersatz für Zabbix, PRTG, Nagios oder ein SIEM,
- kein dauerhafter HTTP-Dienst mit Authentifizierung oder Mehrbenutzerbetrieb,
- keine GUI-Anwendung; das Dashboard ist eine statische Datei,
- keine automatische Gerätesuche und kein Scan eines IPv6-`/64`,
- keine Änderung von Router- oder Switch-Konfigurationen,
- keine TCP-, SNMP- oder Telemetrie-Probe,
- keine Alarmbenachrichtigung per E-Mail, Chat oder Webhook,
- keine Fehlversuchs-, Recovery- oder Hysterese-Logik über mehrere Zyklen,
- keine Raw-Socket-Implementierung; genutzt wird ein Betriebssystemprozess,
- kein separater `Scheduler`, `MonitorService` oder `IClock`,
- kein Zeitraumfilter oder eigenständiger CSV-Exportbefehl.

## 7. Stakeholder

| Stakeholder | Interesse | Erwartung / Beitrag |
|---|---|---|
| Auftraggebende Lehrkraft | fachlich vollständiges und bewertbares Ergebnis | Rahmen, Feedback, Abnahme |
| Product Owner | Nutzen und Priorisierung | ordnet Backlog und nimmt Inkremente ab |
| Scrum Master | funktionierender Arbeitsprozess | moderiert und macht Hindernisse sichtbar |
| Entwicklungsteam | umsetzbare Anforderungen | C++-Entwurf, Implementierung, Tests, Dokumentation |
| Netzwerkverantwortliche | korrekte IPv6-Ziele und Diagnose | liefert Topologie, Adressplan und Testfreigabe |
| Nutzende im Labor | schnelle Übersicht | Feedback zu CLI und Dashboard |
| Betrieb / Support | nachvollziehbare Installation | benötigt Bau-, Start-, Daten- und Loghinweise |

Eine Person darf im Schulprojekt mehrere Rollen übernehmen. Die jeweils gemeinte Verantwortung soll trotzdem erkennbar bleiben.

## 8. Rahmenbedingungen

- C++17 und CMake ab Version 3.20,
- standardmäßig keine externe Laufzeitdatenbank nötig,
- CSV ist Ein- und Standardausgabeformat,
- SQLite wird über `find_package(SQLite3 QUIET)` optional eingebunden,
- reales Ping-Verhalten ist plattformabhängig; Windows nutzt `CreateProcessW`, POSIX `posix_spawn` mit vertrauenswürdigen absoluten Programmpfaden,
- Eingabewerte werden nicht zu einem Shellbefehl zusammengesetzt,
- Cisco Packet Tracer dient zur Netzplanung; sein simuliertes Netz ist nicht automatisch aus dem Hostprogramm erreichbar,
- Beispiele verwenden ausschließlich Dokumentations- oder Laborpräfixe.

## 9. MoSCoW-Priorisierung

### Must have – umgesetzt

- valide Geräteliste aus CSV laden,
- nur aktivierte IPv6-Ziele prüfen,
- realen IPv6-Ping und reproduzierbare Simulation anbieten,
- Erreichbarkeit, Latenz und Probe-Fehler erfassen,
- Servermetriken aus einer optionalen zweiten CSV einbeziehen,
- `HEALTHY`, `WARNING`, `CRITICAL`, `OFFLINE`, `UNKNOWN` korrekt bestimmen,
- Messungen standardmäßig als CSV speichern,
- statisches Dashboard und Logdatei erzeugen,
- einen oder mehrere Zyklen ausführen,
- automatisierte Tests über CTest bereitstellen.

### Should have – umgesetzt oder bedingt verfügbar

- lokalisierte Ping-Latenzen mit Punkt oder Komma auslesen – **IST**,
- kontrollierter Abbruch per `Ctrl+C` zwischen beziehungsweise während der Intervallwartezeit – **IST**,
- SQLite-Backend – **TEILWEISE**, nur wenn SQLite3 beim Build gefunden wurde,
- Dashboard sicher gegen HTML-Injection escapen – **IST**,
- klare CLI-Hilfe, Versions- und SQLite-Featureausgabe – **IST**.

### Could have – Backlog

- konfigurierbare Bewertungsgrenzwerte,
- langlebiger Worker-Pool als mögliche Optimierung gegenüber den bereits über `--jobs` begrenzten parallelen Batches,
- Fehlversuchs- und Recovery-Schwellen gegen Statusflattern,
- Zeitraumfilter und expliziter Exportbefehl,
- zusätzliche TCP-Connect-Probe,
- Benachrichtigung über einen austauschbaren Adapter,
- Trenddiagramme im statischen Dashboard.

### Won't have – aktuelle Version

- Web-API und Benutzerverwaltung,
- automatisches Konfigurieren von Cisco-Geräten,
- vollständiges Netzwerk-Scanning,
- verteilte Agenten oder Cloudbetrieb,
- KI-basierte Anomalieerkennung.

## 10. Product Backlog

### NW6-01 – Projekt reproduzierbar bauen

**Status:** IST · **Priorität:** P1 · **Schätzung:** 3 SP

**Als** Entwicklungsteam **möchten wir** NetWatch6 mit CMake bauen und testen, **damit** das Ergebnis reproduzierbar ist.

Akzeptanzkriterien:

- CMake konfiguriert einen C++17-Build und erzeugt `netwatch6`.
- Mit `NETWATCH6_BUILD_TESTS=ON` entsteht `netwatch6_tests` und CTest kennt den Test.
- Fehlt SQLite3, bleibt der Build mit CSV funktionsfähig und meldet dies.

### NW6-02 – Gerätekonfiguration laden

**Status:** IST · **Priorität:** P1 · **Schätzung:** 5 SP

**Als** betreibende Person **möchte ich** Geräte per CSV konfigurieren, **damit** Änderungen keine Neukompilierung erfordern.

Akzeptanzkriterien:

- Die Spalten `name,ipv6,location,role,enabled` sind erforderlich.
- Ungültige IPv6-Literale und case-insensitiv doppelte Namen werden abgewiesen.
- Deaktivierte Geräte werden geladen, aber im Zyklus nicht geprüft.

### NW6-03 – Servermetriken als zweite Datenquelle nutzen

**Status:** IST · **Priorität:** P1 · **Schätzung:** 3 SP

Akzeptanzkriterien:

- CPU, Arbeitsspeicher und Datenträger werden über den Gerätenamen zugeordnet.
- Werte außerhalb 0 bis 100 werden abgewiesen.
- Eine fehlende optionale Metrikdatei verhindert den Monitoringzyklus nicht.

### NW6-04 – Reale IPv6-Prüfung ausführen

**Status:** IST · **Priorität:** P1 · **Schätzung:** 8 SP

Akzeptanzkriterien:

- `SystemPingProbe` startet das Plattformwerkzeug ohne Shell.
- Erfolg wird primär über den Exit-Code erkannt.
- Timeout, Unerreichbarkeit, fehlendes Werkzeug und interne Fehler werden als `ProbeError` unterschieden.
- Englische und deutsche Latenzausgaben werden verarbeitet.

### NW6-05 – Reproduzierbare Simulation anbieten

**Status:** IST · **Priorität:** P1 · **Schätzung:** 3 SP

Akzeptanzkriterien:

- `--simulate` benötigt kein erreichbares Netzwerk.
- Dasselbe Gerät liefert bei wiederholten Aufrufen dasselbe Simulationsergebnis.
- Simulation kann sowohl Erreichbarkeit als auch Timeout darstellen.

### NW6-06 – Aktuelle Gesundheit bewerten

**Status:** IST · **Priorität:** P1 · **Schätzung:** 5 SP

Akzeptanzkriterien:

- Die fünf Statuswerte entsprechen der Tabelle in Abschnitt 4.
- Ein fehlendes Ping-Werkzeug führt zu `UNKNOWN`, nicht zu `OFFLINE`.
- Fehlende Servermetriken machen ein sonst gesundes, erreichbares Gerät nicht unbekannt.
- Grenzwerte gelten einschließlich 150/500 ms beziehungsweise 80/95 %.

### NW6-07 – Monitoringzyklen orchestrieren

**Status:** IST · **Priorität:** P1 · **Schätzung:** 5 SP

Akzeptanzkriterien:

- Standardmäßig läuft genau ein Zyklus.
- `--interval N` ermöglicht Wiederholung; `--iterations N` begrenzt die Zyklen, `0` bedeutet Dauerbetrieb.
- Aktive Geräte werden innerhalb eines Zyklus parallel geprüft.
- Das Stoppsignal wird während der Wartezeit spätestens nach kurzen Prüfabschnitten erkannt.

### NW6-08 – Messhistorie standardmäßig als CSV speichern

**Status:** IST · **Priorität:** P1 · **Schätzung:** 5 SP

Akzeptanzkriterien:

- Der Header wird nur für eine neue oder leere Datei geschrieben.
- Felder werden CSV-sicher kodiert und können wieder eingelesen werden.
- UTC-Zeit, Gerätedaten, Status, Probe-Ergebnis, optionale Metriken und Detailtext werden gespeichert.

### NW6-09 – SQLite optional verwenden

**Status:** TEILWEISE/IST bei verfügbarem SQLite3 · **Priorität:** P2 · **Schätzung:** 5 SP

Akzeptanzkriterien:

- Wird SQLite3 gefunden, ist `--sqlite DATEI` verfügbar.
- Inserts eines Zyklus laufen in einer Transaktion und nutzen gebundene Parameter.
- Ohne Build-Unterstützung liefert die Auswahl von SQLite eine verständliche Fehlermeldung.

Vorhanden ist ein bedingter SQLite-Roundtriptest. Offen bleiben zusätzliche Fehlerfalltests und eine versionierte Schema-Migration.

### NW6-10 – Statisches Dashboard erzeugen

**Status:** IST · **Priorität:** P1 · **Schätzung:** 5 SP

Akzeptanzkriterien:

- Das Dashboard zeigt Status, Gerät, Standort/Rolle, IPv6, Latenz, Metriken, Verfügbarkeit und Detail.
- Nicht vertrauenswürdige Texte werden HTML-escaped.
- Die Datei wird zunächst temporär geschrieben und anschließend aktiviert.
- Es wird kein Webserver benötigt.

### NW6-11 – Bedienung und Logging bereitstellen

**Status:** IST · **Priorität:** P2 · **Schätzung:** 3 SP

Akzeptanzkriterien:

- CLI-Pfade, Timeout, Zyklussteuerung, Simulation, Dashboard und Speicherbackend sind auswählbar.
- `--help` und `--version` funktionieren ohne Monitoringlauf.
- Start, abgeschlossene Zyklen und Ende werden in die konfigurierte Logdatei geschrieben.

### NW6-12 – Automatisierte Tests ausführen

**Status:** IST · **Priorität:** P1 · **Schätzung:** 5 SP

Akzeptanzkriterien:

- Das Testprogramm enthält 11 benannte Basistests; bei eingebautem SQLite kommt automatisch Test 12 hinzu.
- Es deckt Parser, Konfiguration, Metriken, Statusregeln, Simulation, CSV-Speicher, Dashboard, Anwendungszyklus und Zeitstempel ab.
- Der Rückgabecode ist nur dann `0`, wenn alle Tests erfolgreich sind.

### NW6-13 – Statusflattern unterdrücken

**Status:** BACKLOG · **Priorität:** P3 · **Schätzung:** 8 SP

Akzeptanzidee:

- Fehlversuchs- und Recovery-Schwellen sind konfigurierbar.
- Historischer Zustand wird explizit gespeichert.
- Bestehende Snapshot-Statusnamen bleiben erhalten.

### NW6-14 – Parallelität begrenzen

**Status:** BACKLOG · **Priorität:** P3 · **Schätzung:** 5 SP

Akzeptanzidee:

- Eine konfigurierbare Obergrenze verhindert einen Prozess beziehungsweise Future pro beliebig großem Gerätebestand.
- Zyklusende und Abbruch bleiben deterministisch testbar.

### NW6-15 – Weitere Auswertungs- und Probearten

**Status:** BACKLOG · **Priorität:** P3 · **Schätzung:** 8 SP

Möglicher Umfang: Zeitraumfilter, expliziter CSV-Export, TCP-Probe oder Benachrichtigungsadapter. Ein dauerhaft erreichbarer HTTP-Dienst erfordert eine eigene Sicherheits- und Betriebsentscheidung.

## 11. Vier-Sprint-Plan

Die Tabelle eignet sich als Soll-/Ist-Abgleich für vier Sprints. Bereits vorhandene Funktionen werden als Ergebnis, offene Punkte als nächste Ausbaustufe verstanden.

| Sprint | Sprintziel | Storys | Abnahmefähiges Ergebnis |
|---|---|---|---|
| 1 – Fundament | Bauen und valide Geräte-/Metrikdaten laden | NW6-01 bis NW6-03 | CMake-Build, zwei CSV-Eingaben, Validierungsfehler |
| 2 – Messung | reale und simulierte IPv6-Prüfung mit Snapshot-Bewertung | NW6-04 bis NW6-06 | `ProbeResult`, fünf Statuswerte, reproduzierbare Demo |
| 3 – Produktlauf | Zyklen, CSV-Historie und statisches Dashboard | NW6-07, NW6-08, NW6-10, NW6-11 | ausführbare Monitoringstrecke mit Log und HTML |
| 4 – Härtung | optionale SQLite-Nutzung und automatisierte Qualität | NW6-09, NW6-12; Backlog neu priorisieren | CTest-Nachweis, bedingtes SQLite-Feature, Dokumentation |

Unfertige Backlog-Storys werden nicht als „fast fertig“ gewertet. Insbesondere Fehlerschwellen, ein langlebiger Worker-Pool und zusätzliche Probearten bleiben ausdrücklich Zukunftswünsche; die Parallelität ist bereits durch `--jobs` begrenzt.

## 12. Abnahmekriterien Version 0.1.0

Die Version ist abnahmefähig, wenn sie mit der dokumentierten Toolchain baut, alle 11 CSV-Tests beziehungsweise alle 12 Tests eines SQLite-Builds bestehen, ein Simulationslauf die CSV-Historie sowie das statische Dashboard erzeugt und ein freigegebener realer IPv6-Test das Plattform-Ping korrekt abbildet. Ob SQLite verfügbar ist, muss über `--version` erkennbar sein; fehlendes SQLite darf den CSV-Standardbetrieb nicht verhindern.
