# CI/CD-Pipeline und Zielumgebungen

## Ziel und Abgrenzung

Die Pipeline stellt sicher, dass NetWatch6 auf Linux und Windows reproduzierbar konfiguriert,
gebaut und getestet werden kann. GitHub Actions und GitLab CI bilden denselben Kernablauf ab:

**Schulischer Nachweisstand:** Die Dateien beschreiben eine technisch ausführbare Pipeline.
Ein Remote-Repository und ein tatsächlicher Remote-CI-Lauf wurden bisher nicht eingerichtet.
Nach Rückmeldung des Nutzers akzeptiert die Berufsschule für diese Aufgabe die theoretische
Umsetzbarkeit; ein grünes Remote-Protokoll wird daher nicht als bereits vorhandener Nachweis
ausgegeben.

1. CMake konfiguriert das C++17-Projekt.
2. Der Build erzeugt `netwatch6` und – bei aktivierten Tests – `netwatch6_tests`.
3. CTest führt die registrierten Tests aus und gibt Fehlerausgaben vollständig aus.
4. GitLab CI soll zusätzlich ein portables CSV-only-Archiv erzeugen. Der SQLite-fähige Build wird vor dem Paketjob mit CTest geprüft.
5. GitHub Actions baut das Dockerfile und führt den unprivilegierten Simulationsstart aus.

GitLab ist für die optionale Produktionsdemo vorgesehen, weil der vorhandene Paketjob das
geprüfte Archiv bereits für einen separaten Job bereitstellt. Die Demo läuft befristet im
Runner und verwendet Simulationsdaten. Eine Ausführung auf einem Remote-Runner oder
einem realen Netzwerksensor ist bisher nicht nachgewiesen.

## Ablauf

```mermaid
sequenceDiagram
    autonumber
    actor Dev as Entwickler/in
    participant Git as GitHub oder GitLab
    participant CI as CI-Runner
    participant CMake as CMake/Compiler
    participant Test as CTest
    participant Store as Artefaktspeicher

    Dev->>Dev: Änderung lokal prüfen und committen
    Dev->>Git: Commit pushen (Git über SSH/HTTPS)
    Git->>CI: Pipeline-Ereignis
    CI->>Git: Commit für die Testumgebung auschecken (Git über HTTPS)
    CI->>CMake: Build konfigurieren und Tests aktivieren
    opt GitLab
        CI->>CI: Statische Analyse mit clang-tidy vor dem Build
    end
    CI->>CMake: Anwendung und Tests mit Compilerwarnungen bauen
    CMake-->>CI: Anwendung und Testprogramm
    CI->>Test: CTest startet Unit- und Integrationstests
    Test-->>CI: Ergebnis und Fehlerprotokoll
    alt GitLab und Tests erfolgreich
        CI->>Store: Installiertes Paket hinterlegen (GitLab-Artefakt über HTTPS)
        opt Standardbranch
            Store-->>CI: Paket an Demo-Job übergeben (HTTPS)
            CI->>CI: Paket starten und HTML/JSON wiederholt prüfen (HTTP über Loopback)
            CI->>Store: Prüfbericht und Demoausgaben hinterlegen (HTTPS)
        end
    else Fehler
        CI-->>Git: Pipeline fehlgeschlagen
    end
    CI-->>Git: Status fuer Commit/Merge Request
```

## Umgebungen

| Umgebung | Zweck | Toolchain | Ergebnis |
| --- | --- | --- | --- |
| Lokale Entwicklung | Implementierung und schnelle Tests | CMake 3.20+, C++17-Compiler, CTest | lokaler Build |
| GitHub `ubuntu-latest` | Linux- und SQLite-Kompatibilität | CMake, GCC und `libsqlite3-dev` | Debug-/Release- und SQLite-Testlauf |
| GitHub `windows-latest` | Windows-/MSVC- und SQLite-Kompatibilität | Visual Studio, vcpkg und SQLite | Debug-/Release- und SQLite-Testlauf |
| GitHub CSV-Fallback | Build ohne optionale Datenbank | Ubuntu, `NETWATCH6_WITH_SQLITE=OFF` | Nachweis des dependency-freien Kerns |
| GitLab `debian:bookworm-slim` | reproduzierbarer Linux-Build | GCC, CMake, SQLite | SQLite-Testlauf und portables CSV-only-`tar.gz` |
| GitHub Docker-Job | Dockerfile und Laufzeitrechte prüfen | Docker Build/Run | unprivilegierter Simulations-Smoke-Test |
| Docker Build-Stage | reproduzierbarer Container-Build | GCC, CMake, Ninja, SQLite | installierter Release-Build |
| Docker Runtime-Stage | sicherer Einmallauf | Debian Bookworm, unprivilegierter Benutzer | `netwatch6 --simulate --once` |
| Produktiver Sensor | spätere Live-Überwachung | betriebssystemspezifisch | nicht automatisch ausgerollt |

Die Pipeline setzt für Tests `NETWATCH6_BUILD_TESTS=ON`. Der Container deaktiviert Tests,
weil die Tests bereits vor der Image-Erstellung in der CI geprüft werden. Das finale Image
enthält keine Compiler oder Build-Werkzeuge.

## Protokolle und Schnittstellen

### Pipeline und Artefakte

| Protokoll/Schnittstelle | Verwendung | Sicherheitsanforderung |
| --- | --- | --- |
| Git über HTTPS oder SSH | Quellcode-Push und Checkout | geschützte Zugangsdaten, Host-Key-/TLS-Prüfung |
| HTTPS | CI-API, Statusmeldungen und Artefakt-Download | TLS, kurzlebige CI-Tokens |
| CI-Artefakt-API | Ablage des GitLab-`tar.gz` | Zugriff über Projektberechtigungen |
| OCI Registry API über HTTPS | optionale spätere Image-Verteilung | signierte Images und unveränderliche Tags empfohlen |

Secrets gehören in die Secret-/Variable-Verwaltung der jeweiligen Plattform und niemals in
Repository-Dateien. Für die aktuelle Pipeline werden keine Anmeldedaten außer dem automatisch
bereitgestellten Checkout-Token benötigt.

### NetWatch6 im Container

Der voreingestellte Containerlauf nutzt nur Simulationsdaten und endet nach einem Messzyklus.
Er benötigt deshalb weder Host-Netzwerkzugriff noch zusätzliche Linux-Capabilities. Ein
realer Lauf verwendet das Betriebssystemprogramm `ping` und benötigt dieses zusätzlich im
Runtime-Image. Der Standardcontainer installiert es bewusst nicht, weil er ausschließlich die
Simulation demonstriert. Falls ein späteres Image reale IPv6-Pings ausführt, sind Paket,
Netzwerkmodus und die minimal notwendigen Ping-Berechtigungen gezielt zu ergänzen; ein
pauschales `--privileged` ist dafür nicht vorgesehen.

## Protokollierung und Aufbewahrung

Jeder Runner schreibt Konfiguration, Compilerdiagnosen und die CTest-Ausgabe in das jeweilige
Jobprotokoll. `CTEST_OUTPUT_ON_FAILURE=1` und `--output-on-failure` sorgen dafür, dass bei einem
Fehler nicht nur der Testname, sondern auch seine Diagnose sichtbar ist. Lokal liegt der letzte
ausführliche CTest-Lauf normalerweise unter `build/Testing/Temporary/LastTest.log`.

GitLab bewahrt die CTest-Dateien aus `build/Testing/Temporary` sieben Tage und das erstellte
Paket 30 Tage auf. GitHub verwendet für Jobprotokolle die im Repository konfigurierte
Aufbewahrungsdauer; die Workflow-Datei lädt derzeit keine Binärartefakte hoch. Laufzeitdaten
von NetWatch6, etwa Messwerte oder `logs/netwatch6.log`, sind keine CI-Artefakte und werden von
den Pipelines nicht gesammelt.

Protokolle dürfen keine Tokens, Zugangsdaten, vollständigen privaten IPv6-Inventare oder
sonstige sensible Konfigurationswerte enthalten. Vor einer späteren zentralen Übertragung sind
Aufbewahrungsfrist, Zugriffsschutz und Maskierung solcher Felder festzulegen.

## Lokaler Build und Test

Voraussetzungen sind CMake 3.20 oder neuer, ein C++17-fähiger Compiler und CTest. Aus dem
Projektstamm werden dieselben Befehle wie in der CI ausgeführt:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DNETWATCH6_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure
```

Bei einem Multi-Config-Generator, insbesondere Visual Studio, bestimmt `--config Release` die
zu bauende Konfiguration. Bei einem Single-Config-Generator legt
`CMAKE_BUILD_TYPE=Release` sie während der Konfiguration fest.

Eine lokale optionale statische Analyse lässt sich ohne Änderung am Projekt aktivieren:

```sh
cmake -S . -B build-tidy \
  -DCMAKE_BUILD_TYPE=Debug \
  -DNETWATCH6_BUILD_TESTS=ON \
  -DCMAKE_CXX_CLANG_TIDY=clang-tidy
cmake --build build-tidy --parallel
```

Die Datei `.clang-tidy` definiert dafür die Prüfregeln. Die GitHub-Formatprüfung mit
`.clang-format` ist als Hinweisjob (`continue-on-error`) ausgeführt: Unterschiede zwischen den
auf Hosted Runnern installierten Clang-Versionen blockieren dadurch keinen fachlich korrekten
Build. Format- und Analysefehler sollten trotzdem vor dem Merge bereinigt werden.

## GitHub Actions

Die Workflow-Datei `.github/workflows/ci.yml` reagiert auf Pushes, Pull Requests und manuelle
Starts. Eine Matrix prüft beide Betriebssysteme jeweils als Debug- und Release-Build. Linux
installiert SQLite und weist die aktivierte Funktion sowie den bedingten SQLite-Test nach. Ein
eigener CSV-Fallback-Job baut mit explizit deaktiviertem SQLite. Ein
Fehler in einer Matrixvariante bricht die anderen Varianten nicht vorzeitig ab; dadurch bleibt
sichtbar, ob ein Problem nur eine bestimmte Plattform betrifft.

Empfohlene Repository-Einstellungen:

- Den Job `build-and-test` als verpflichtenden Statuscheck der geschützten Hauptbranch setzen.
- Direkte Pushes auf die Hauptbranch sperren und Pull Requests verlangen.
- Abhängige Actions auf geprüfte Versionen beziehungsweise Commit-SHAs festlegen, wenn das
  Projekt in eine produktive Lieferkette übergeht.
- Schreibrechte des Workflow-Tokens nicht erweitern, solange kein Release veröffentlicht wird.

## GitLab CI

Die Datei `.gitlab-ci.yml` verwendet die Stufen `quality`, `build`, `test`, `package` und `deploy`. Der Build-Ordner
wird als kurzlebiges Artefakt an die Folgestufen übergeben. Die Testprotokolle bleiben auch bei
einem Fehler sieben Tage verfügbar. Bei Erfolg erzeugt die Package-Stufe ein Archiv unter
`dist/`; es bleibt 30 Tage abrufbar. Vor dem Packen startet ein Smoke-Test die installierte
Anwendung aus einem leeren Arbeitsverzeichnis. Damit wird zusätzlich geprüft, dass die
Beispielkonfiguration im Installationsbaum selbstständig gefunden wird.

Für das Paket muss das CMake-Projekt eine Installationsregel für das Programm besitzen, zum
Beispiel `install(TARGETS netwatch6 RUNTIME DESTINATION bin)`. Dadurch verwenden GitLab und
Docker denselben definierten Installationsbaum, statt einen generatorabhängigen Binärpfad zu
erraten.

Empfohlene GitLab-Einstellungen:

- Die Teststufe als Voraussetzung für das Zusammenführen konfigurieren.
- Runner-Tags ergänzen, falls nur verwaltete Runner verwendet werden dürfen.
- Artefakt-Aufbewahrung für Releases separat verlängern; CI-Artefakte sind kein dauerhaftes
  Release-Repository.

## Container bauen und ausführen

```sh
docker build --pull -t netwatch6:local .
docker run --rm netwatch6:local
```

Der zweite Befehl verwendet die sicheren Standardargumente `--simulate --once`. Weitere
Argumente ersetzen lediglich `CMD`; der feste Programmeinstieg bleibt erhalten:

```sh
docker run --rm netwatch6:local --help
docker run --rm netwatch6:local --simulate --once
```

Das Image läuft mit der numerischen, unprivilegierten Benutzer-ID `65532`. Sein Arbeitsordner
ist `/opt/netwatch6/share/netwatch6`; dort liegen die installierte Beispielkonfiguration und
die schreibbaren Verzeichnisse `data`, `dashboard` und `logs`. Wenn eines davon durch ein Volume
ersetzt wird, muss das Zielverzeichnis für die ID `65532` schreibbar sein. Live-Capture wird
nicht durch den Standardcontainer aktiviert.

## Versionierung und spätere Auslieferung

### Befristete Produktionsdemo

Auf dem Standardbranch übernimmt `deploy_demo` das Archiv aus `package`. Der Job extrahiert die installierte Anwendung in ein eigenes Verzeichnis und startet sie mit Simulationsdaten. `scripts/monitor-demo.py` stellt die beiden erzeugten Dateien auf einer dynamischen Loopback-Adresse bereit. Während des Laufs prüft das Skript drei unterschiedliche Messzyklen auf eine aktuelle JSON-Antwort, die erwartete Schemaversion, mindestens ein Gerät und ein verfügbares HTML-Dashboard. Scheitert die Prüfung, schlägt der Job fehl. Bereitstellung und HTTP-Server enden mit dem Lauf.

Bei erfolgreicher Ausführung enthält `demo-report/` die Prüfzeilen in `health.jsonl`, Messhistorie, Anwendungslog und beide Ausgaben. Das Skript kann auch auf einem freigegebenen Linux-Rechner mit Python 3 und einer via CMake installierten Anwendung gestartet werden.

```sh
python3 scripts/monitor-demo.py /pfad/zur/installation/bin/netwatch6 demo-report
```

GitLab referenziert den Lauf als befristete Umgebung `demo-produktion`. Die beim Test verwendete HTTP-Adresse ist nur innerhalb des Runners erreichbar. Die Weitergabe des Pakets folgt dem [GitLab-Artefaktmodell](https://docs.gitlab.com/ci/jobs/job_artifacts/) und die Umgebung verwendet [GitLabs Deployment-Konfiguration](https://docs.gitlab.com/ci/environments/).

### Zielbild für eine spätere Veröffentlichung

Für eine reproduzierbare Veröffentlichung empfiehlt sich folgender Ausbau:

1. Einen signierten, unveränderlichen Git-Tag erstellen.
2. Die bereits erfolgreiche Build-/Testpipeline als Voraussetzung verwenden.
3. Paket und Container-Image mit derselben semantischen Version kennzeichnen.
4. Prüfsummen sowie eine Software Bill of Materials (SBOM) erzeugen.
5. Artefakte signieren und erst nach einer Freigabe in die Zielumgebung übertragen.

Diese Schritte sind noch nicht automatisiert. Insbesondere findet aktuell kein Push in eine
Container Registry und kein Zugriff auf Produktivsysteme statt.

## Fehlersuche

| Symptom | Prüfung | Maßnahme |
| --- | --- | --- |
| Konfiguration schlägt fehl | CMake-Version und Compiler-Ausgabe | lokal mit CMake 3.20+ reproduzieren |
| Tests werden nicht gefunden | Ausgabe von `ctest -N --test-dir build` | `NETWATCH6_BUILD_TESTS=ON` prüfen |
| Nur Windows schlägt fehl | Pfade, Dateinamen-Großschreibung, Socket-API | keine POSIX-Annahmen in gemeinsamem Code |
| Paket ist leer | CMake-Installationsregeln | `netwatch6` nach `bin` installieren |
| Docker-Build findet das Ziel nicht | Targetname und Configure-Log | CMake-Target `netwatch6` bereitstellen |
| Formatjob ist gelb | lokale Clang-Version und Diff | passende Version nutzen und Dateien formatieren |

Zur Diagnose sollte zuerst der vollständige CMake-/CTest-Log des betroffenen Jobs verwendet
werden. Sensible CI-Variablen dürfen auch in Debug-Ausgaben nicht protokolliert werden.
