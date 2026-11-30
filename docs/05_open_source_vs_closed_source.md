# NetWatch6 – Open Source und Closed Source

## 1. Ziel der Betrachtung

NetWatch6 kombiniert offene Standards und Open-Source-Werkzeuge mit proprietären Netzwerkprodukten. Dieses Kapitel bewertet nicht pauschal „offen = gut“ oder „geschlossen = schlecht“, sondern Eignung, Lizenz, Wartbarkeit, Kosten, Nachvollziehbarkeit und Abhängigkeiten für das Schulprojekt.

Lizenzangaben sind vor Veröffentlichung oder Weitergabe anhand der mitgelieferten Lizenztexte und offiziellen Herstellerseiten erneut zu prüfen. „Kostenlos nutzbar“ ist nicht dasselbe wie „Open Source“.

## 2. Begriffe

- **Open Source:** Quellcode liegt unter einer Lizenz vor, die Nutzung, Einsicht, Änderung und Weitergabe unter Bedingungen erlaubt.
- **Closed Source / proprietär:** Quellcode und Änderungsrechte sind nicht allgemein verfügbar; Nutzung richtet sich nach Herstellervertrag beziehungsweise EULA.
- **Offener Standard:** öffentlich spezifizierte Schnittstelle oder Technologie. Eine Implementierung eines offenen Standards kann trotzdem proprietär sein.
- **Lock-in:** Wechselkosten oder technische Abhängigkeit, durch die ein Anbieter, Dateiformat oder Produkt nur schwer ersetzt werden kann.

## 3. Konkreter Stack

| Bestandteil | Einordnung | Nutzen in NetWatch6 | Lizenz-/Betriebshinweis |
|---|---|---|---|
| C++17-Sprachstandard | offener, standardisierter Sprachansatz; kein einzelnes Produkt | tatsächlich konfigurierte Kernimplementierung | Compiler und Standardbibliothek haben jeweils eigene Lizenzen |
| GCC / Clang | Open Source | mögliche Compiler auf Linux/Windows-Toolchains | konkrete Distribution und Runtime-Lizenzen dokumentieren |
| MSVC / Visual Studio Build Tools | proprietäre Microsoft-Werkzeuge | mögliche Windows-Toolchain | Nutzung kann kostenlos erlaubt sein, bleibt aber nicht Open Source |
| CMake | Open Source | plattformübergreifende Build-Beschreibung | Lizenzdatei der eingesetzten Version beachten |
| Git | Open Source | Versionsverwaltung, Nachvollziehbarkeit | Repository kann lokal oder bei beliebigem Dienst liegen |
| CSV | offenes Textformat | Standard für Geräte, Metriken und Messhistorie | benötigt keine externe Bibliothek; konkrete Spalten sind projektspezifisch dokumentiert |
| SQLite | gemeinfreier/public-domain-orientierter Quellcode | optionales lokales Messbackend | wird nur eingebaut, wenn CMake SQLite3 findet; Binärpaket getrennt prüfen |
| Eigenes C++-Testprogramm + CTest | Projektcode plus CMake | 11 Tests im CSV- und 12 Tests im SQLite-Build ohne externes Testframework | reduziert Abhängigkeiten, bietet aber weniger Komfort als ein spezialisiertes Framework |
| Betriebssystem-`ping` | plattformabhängig, Lizenz je Betriebssystem/Paket | reale IPv6-Prüfung als Kindprozess ohne Shell | Verfügbarkeit, Optionen und Ausgabe unterscheiden sich zwischen Windows, Linux und macOS |
| Statisches HTML | offenes Textformat und Webstandard | lokales Dashboard ohne Server/API | wird als Datei erzeugt; keine CDN-Abhängigkeit |
| Cisco Packet Tracer | proprietär | Topologie, VLAN-/Routing-Übungen, Demonstration | kostenlose Verfügbarkeit macht es nicht zu Open Source; Konto/EULA und `.pkt`-Format beachten |
| Cisco IOS/IOS XE und Cisco-Hardware | proprietär | Zielumgebung und CLI-Konfiguration | herstellerspezifische Befehle/Funktionen; Lizenz und Gerätezugang beachten |
| IPv6, ICMPv6 und SSH | offene Standards | Ping-Messung und Gerätebetrieb | Standardkonformität reduziert Lock-in, Implementierungen können proprietär sein |

## 4. Vergleich

| Kriterium | Open Source | Closed Source |
|---|---|---|
| Einblick / Lernwert | Implementierung kann untersucht werden | internes Verhalten meist nur über Dokumentation sichtbar |
| Anpassbarkeit | bei passender Lizenz selbst änderbar | abhängig von Herstellerfunktionen und Roadmap |
| Support | Community, Dienstleister oder Eigenverantwortung | oft zentraler Herstellersupport, abhängig vom Vertrag |
| Kosten | keine Lizenzkosten möglich, aber Betrieb kostet Zeit | Lizenz-, Abo- oder Gerätekosten möglich |
| Sicherheit | Quellprüfung möglich; Qualität nicht automatisch garantiert | Herstellerprüfungen möglich; externe Prüfung eingeschränkt |
| Langzeitverfügbarkeit | Fork und Eigenpflege prinzipiell möglich | Produktabkündigung kann Migration erzwingen |
| Integration | offene APIs und Formate häufig, aber nicht garantiert | oft komfortabel im Herstellerökosystem |
| Haftung/Gewährleistung | häufig weitgehend ausgeschlossen | je nach Vertrag definierte Zusagen möglich |

## 5. Bewertung für NetWatch6

### C++ und CMake

Standard-C++ verhindert keinen Plattformcode, erleichtert aber den Wechsel zwischen Toolchains. CMake beschreibt die vorhandenen Ziele unabhängig von einer einzelnen IDE. NetWatch6 pflegt deshalb keine ausschließlich in einer Visual-Studio-Projektdatei liegenden Build-Informationen. Die Windows-/POSIX-Unterschiede des Ping-Prozesses bleiben in `SystemPingProbe` gekapselt; die Anwendung sieht nur `INetworkProbe`.

### Git

Git selbst bindet das Projekt nicht an GitHub, GitLab oder Azure DevOps. Remote-URLs, CI-Dateien und Zugriffsverwaltung können an einen Dienst binden. Das Repository muss lokal vollständig klon- und baubar bleiben; Export und Backup dürfen nicht von einer Weboberfläche abhängen.

### SQLite

CSV ist das tatsächlich voreingestellte Backend und hält den Standardbuild frei von einer Datenbankpflicht. SQLite passt als optionale Ergänzung zur kleinen lokalen Monitoring-Anwendung: kein separater Server, transaktionale Speicherung und eine transportierbare Datei. `NETWATCH6_WITH_SQLITE` ist in CMake zwar standardmäßig aktiviert, das Backend wird aber nur kompiliert, wenn `find_package(SQLite3 QUIET)` erfolgreich ist; andernfalls bleibt CSV verfügbar.

Das aktuelle SQLite-Backend legt eine Tabelle `measurements` und einen Index an, nutzt WAL sowie gebundene Insert-Parameter. Eine versionierte Schema-Migration existiert noch nicht und ist deshalb eine konkrete Backlog-Maßnahme, nicht Teil des Ist-Stands.

### Betriebssystem-Ping und statisches Dashboard

Die reale Messung verwendet bewusst das vorhandene `PING.EXE`, `ping` oder `ping6`. Dadurch ist keine Raw-Socket-Bibliothek nötig. Lock-in entsteht dennoch durch unterschiedliche Programmoptionen und Ausgabeformate. NetWatch6 begrenzt dies durch `INetworkProbe`, getrennte Prozessargumente und eine Simulation, die ohne Netzwerkwerkzeug läuft.

Das Dashboard ist eine selbstständige HTML-Datei. Es gibt aktuell keinen HTTP-Server, keine REST-API und keine JavaScript-/CDN-Abhängigkeit. Dadurch bleibt die Anzeige einfach transportierbar; Aktualisierung und Zugriffskontrolle sind Sache des lokalen Datei-/Webserverbetriebs außerhalb von NetWatch6.

### Packet Tracer und Cisco

Packet Tracer ist für Lernen und Demonstration sehr nützlich, bildet aber nicht jedes reale Geräteverhalten ab. Die `.pkt`-Datei und simulierten Gerätetypen sind an Cisco gebunden. Auch CLI-Beispiele wie `encapsulation dot1Q`, Interface-Namen und IOS-Kommandos sind nicht unverändert auf andere Hersteller übertragbar.

Die NetWatch6-Kernfunktion sollte daher über standardisierte IPv6-Protokolle prüfen und keine Cisco-spezifische Steuerung voraussetzen. Cisco bleibt eine konkrete Laborplattform, nicht die fachliche Identität der Anwendung.

## 6. Lock-in-Risiken und Gegenmaßnahmen

| Risiko | Auswirkung | Gegenmaßnahme |
|---|---|---|
| Nur `.pkt` als Netzdokumentation | ohne Packet Tracer kaum nutzbar | Topologie zusätzlich als Mermaid/PDF und Adressplan als Markdown/CSV pflegen |
| Cisco-spezifische CLI im fachlichen Kern | anderer Hersteller kaum integrierbar | NetWatch6 nutzt nur IPv6-Ping; Cisco-Kommandos bleiben separate Betriebsdokumentation |
| Visual-Studio-only Build | andere Toolchain/CI scheitert | CMake als alleinige Build-Quelle; mindestens zweite Toolchain regelmäßig bauen |
| Unterschiedliche Betriebssystem-Pingprogramme | Optionen/Ausgaben weichen ab | `INetworkProbe`, gekapselte Windows-/POSIX-Zweige, Simulation und Plattformtests |
| Begrenzte `std::async`-Batches statt langlebigem Pool | pro Batch entstehen neue Tasks | `--jobs` passend setzen; langlebigen Worker-Pool bei großem Bestand evaluieren |
| SQLite-Schema ohne Versionierung | spätere Updates werden riskant | Migrationen, Schema-Version, Datenwörterbuch und Backup-Test als Backlog |
| Proprietäre SQLite-Erweiterung | Datenbank nicht mehr allgemein lesbar | nur benötigten Standardumfang verwenden; Abhängigkeit dokumentieren |
| Cloudgebundenes Git-Board | Historie/Issues bei Dienstwechsel schwer nutzbar | regelmäßiger Repository-/Issue-Export, neutrale Story-IDs in Dokumentation |
| Herstellerkonto für Packet Tracer | Zugriff im Unterricht eingeschränkt | Installationsvoraussetzungen früh prüfen; statische Nachweise zusätzlich abgeben |
| Undokumentierte Bibliotheken | Lizenz- und Updateproblem | Dependency-Inventar mit Version, Quelle, Lizenz und Zweck |

## 7. Auswahlkriterien für Abhängigkeiten

Vor Aufnahme einer Bibliothek werden folgende Fragen beantwortet:

1. Löst sie ein konkretes Problem besser als eine kleine eigene Abstraktion?
2. Passt ihre Lizenz zur geplanten Weitergabe von NetWatch6?
3. Ist die Version reproduzierbar beziehbar und wird das Projekt gepflegt?
4. Funktioniert sie mit den vereinbarten Compilern und Plattformen?
5. Kann sie hinter einer eigenen schmalen Schnittstelle ausgetauscht werden?
6. Entsteht eine transitive Abhängigkeit mit anderer Lizenz oder Netzpflicht beim Build?
7. Gibt es einen dokumentierten Update- und Sicherheitsweg?

Ein minimales Inventar kann so geführt werden:

| Name | Version | Quelle | Lizenz | Zweck | direkt/transitiv | Austauschweg |
|---|---|---|---|---|---|---|
| `<PAKET>` | `<VERSION>` | `<URL/PAKETQUELLE>` | `<LIZENZ>` | `<ZWECK>` | `<ART>` | `<PLAN>` |

## 8. Lizenz- und Veröffentlichungscheckliste

- [ ] Jede direkte und transitive Abhängigkeit ist im Inventar erfasst.
- [ ] Lizenztext und erforderliche Hinweise werden mit der Abgabe/Distribution geliefert.
- [ ] Statisch versus dynamisch gelinkte Bibliotheken wurden lizenzseitig bewertet.
- [ ] Es werden keine Cisco-Images, Herstellerdokumentationen oder fremden Binärdateien unerlaubt weiterverteilt.
- [ ] Packet-Tracer-Dateien enthalten keine echten Zugangsdaten oder produktiven Adressen.
- [ ] Beispielkonfigurationen verwenden nur Platzhalter, ULA oder Dokumentationspräfixe.
- [ ] Drittanbieter-Code ist klar von eigenem Code unterscheidbar.
- [ ] Ein Software-Bill-of-Materials-ähnliches Inventar kann erzeugt werden.
- [ ] Die gewählte Lizenz für eigenen NetWatch6-Code ist vor öffentlicher Veröffentlichung ausdrücklich beschlossen.

## 9. Empfehlung

Für NetWatch6 empfiehlt sich der bereits angelegte **offene, portable Kern** aus Standard-C++, CMake, Git und CSV, ergänzt um **optionales SQLite**, sowie eine klar getrennte proprietäre Laborumgebung aus Packet Tracer und Cisco-Geräten. Diese Kombination erfüllt Lern- und Praxisziele, wenn folgende Leitplanken eingehalten werden:

- standardisierte Protokolle statt Herstellersteuerung im Kern,
- CMake statt IDE-exklusiver Build-Definition,
- `INetworkProbe` als Grenze für den plattformabhängigen Ping beibehalten,
- CSV als offenen Standardpfad erhalten und SQLite weiterhin optional bauen,
- versionierte Datenbankmigrationen vor der ersten Schemaänderung ergänzen,
- herstellerneutrale Dokumentation zusätzlich zur `.pkt`-Datei,
- vollständiges Lizenz- und Abhängigkeitsinventar.

Ob der eigene NetWatch6-Code später Open Source veröffentlicht wird, ist eine separate Projektentscheidung. Dabei müssen Rechte aller Beteiligten, schulische Vorgaben, verwendete Bibliotheken und die gewünschte Lizenz gemeinsam geklärt werden.

## 10. Gesellschaftliche Folgen und demokratische Kontrolle

Bei öffentlichen Diensten ist es wichtig, dass alle Bürgerinnen und Bürger Zugang haben und dass Entscheidungen überprüfbar bleiben. Wenn eine Behörde Formulare oder Nachweise nur in einem proprietären Format anbietet, kann der Zugang von einem Kauf, einem Konto oder einer bestimmten Plattform abhängen. Wenn Behörden eine wichtige digitale Funktion nur mit Unterstützung eines einzigen Unternehmens prüfen oder ändern können, schwächt das ihre Handlungsfähigkeit. Anbieterwechsel können dann teuer werden und öffentliche Daten schwieriger zugänglich machen.

Die Lizenz ist ein Faktor unter mehreren. Offener Quellcode ermöglicht unabhängige Prüfung und Weiterentwicklung, braucht aber Personal, Finanzierung und gepflegte Veröffentlichungen. Ein proprietäres Produkt kann zugänglich und austauschbar sein, wenn es offene Standards, vertraglich gesicherte Exporte und unabhängige Prüfungen unterstützt. Für NetWatch6 lässt sich der Unterschied konkret zeigen. Das Cisco-Labor wird zusätzlich mit einer lesbaren Port- und Adressmatrix dokumentiert. Die Messdaten bleiben als CSV und JSON unabhängig von Packet Tracer auswertbar.

| Bereich | Sinnvolle Maßnahmen |
|---|---|
| Unternehmen | Datenexport und Wiederherstellung regelmäßig ausprobieren, Schnittstellen dokumentieren, einen Anbieterwechsel vertraglich vorbereiten und Gesamtkosten über den Lebenszyklus vergleichen. |
| Staat und Verwaltung | Bei Beschaffung offene und barrierearme Schnittstellen, unabhängige Prüfungen und Datenportabilität berücksichtigen. Öffentliche Unterlagen in allgemein lesbaren Formaten anbieten und bei wichtigen Diensten einen alternativen Zugang vorsehen. |
| Private Haushalte | Wichtige Dateien in verbreiteten offenen Formaten sichern, Exporte vor einem Abo-Wechsel ausprobieren und Datenschutz sowie Aktualisierungen bei der Produktauswahl berücksichtigen. |

Ein Beispiel für eine öffentliche Strategie zur Förderung offener Standards und wiederverwendbarer Software ist die [Open-Source-Strategie der Europäischen Kommission](https://commission.europa.eu/about/departments-and-executive-agencies/digital-services/open-source-software-strategy_en).
