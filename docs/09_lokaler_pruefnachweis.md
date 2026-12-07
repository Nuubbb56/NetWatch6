# Lokaler Prüfnachweis

## Stand

- Datum: 25.09.2026
- Plattform: Windows, x64
- Compiler: Microsoft C/C++ 19.51.36248
- Sprachstandard: C++17
- Projektversion: NetWatch6 0.1.0

## Erfolgreich geprüft

1. Sämtliche CSV-only-Quellen einschließlich CLI und Tests wurden mit `/W4`,
   `/permissive-`, `/EHsc`, `/utf-8` und `/Zs` ohne Diagnose syntaktisch geprüft.
2. Die SQLite-spezifischen Quellen und der bedingte Test wurden mit
   `NETWATCH6_HAS_SQLITE=1` gegen einen SQLite-Header ohne Diagnose syntaktisch geprüft.
3. Die vollständige CSV-only-Testsuite wurde zu `netwatch6_tests.exe` kompiliert und
   gelinkt. Damit sind auch Symbolauflösung und die Windows-Systembibliothek `ws2_32`
   geprüft.
4. `clang-format --dry-run --Werror` wurde auf `include/`, `src/` und `tests/`
   erfolgreich ausgeführt.
5. `CMakePresets.json` wurde als JSON gelesen; beide PowerShell-Skripte wurden mit dem
   PowerShell-Parser geprüft.

## Umgebungsbedingte Grenze

Die lokal erzeugte, nicht signierte Test-EXE durfte auf dem verwendeten Schul-/Arbeitsrechner
durch die Windows-Ausführungsrichtlinie nicht gestartet werden (`Zugriff verweigert`). Das gilt
auch außerhalb der Dateisystem-Sandbox. Der **aktuelle** gehärtete Stand hat deshalb lokal
keinen behaupteten 11/11-Lauf. Ein früherer, noch nicht alle Härtungsänderungen enthaltender
Stand bestand 11/11 Tests; dieser ältere Lauf ersetzt keinen finalen Nachweis.

Zum Stand vom 25.09.2026 lagen die GitHub- und GitLab-Konfigurationen vor. Nach Aussage
des Nutzers genügt der Berufsschule für die CI die theoretische Umsetzbarkeit. Der Stand
auf GitHub ist im Abschnitt „Ergänzung vom 07.12.2026“ dokumentiert.

## Reproduktionsbefehle

```text
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

CSV-only kann zusätzlich explizit geprüft werden:

```text
cmake -S . -B build/csv -DNETWATCH6_WITH_SQLITE=OFF -DNETWATCH6_BUILD_TESTS=ON
cmake --build build/csv
ctest --test-dir build/csv --output-on-failure
```

Dieser Nachweis dokumentiert nur tatsächlich beobachtete Ergebnisse. Eine grüne Remote-Pipeline,
ein Packet-Tracer-Test und ein realer IPv6-Labortest sind getrennte Abgabenachweise.

## Ergänzung zum Abgabestand vom 30.11.2026

- Die Anwendung und das Testprogramm wurden unter Windows x64 mit MSVC im CSV-Build kompiliert und gelinkt. `/W4 /WX` behandelte Compilerwarnungen als Fehler. Die Windows-EXE verwendet die statisch gelinkte MSVC-Laufzeit.
- `clang-format --dry-run --Werror` lief für `include/`, `src/` und `tests/` erfolgreich.
- `clang-tidy` führte die `clang-analyzer-*`-Prüfungen für `application.cpp`, `dashboard.cpp` und `status_json.cpp` erfolgreich aus.
- `python -m py_compile scripts/monitor-demo.py` bestätigte die Syntax des Demo-Skripts.
- Der Start des neu erstellten Testprogramms meldete erneut **„Zugriff verweigert“**.

## Ergänzung vom 07.12.2026

- Der [erste GitHub-Actions-Lauf](https://github.com/Nuubbb56/NetWatch6/actions/runs/46421891591)
  endete ohne Build- oder Testjobs. Der Linux-SQLite-Befehl ist jetzt als YAML-Block formuliert.
  Der Ergebnisstand der neuen Builds steht in [GitHub Actions](https://github.com/Nuubbb56/NetWatch6/actions).
- Im [GitHub-Lauf Nr. 2](https://github.com/Nuubbb56/NetWatch6/actions/runs/47788336160)
  bestanden Ubuntu Debug, Ubuntu Release, CSV-only und der Docker-Simulationsstart ihre
  Laufprüfungen. Der Windows-Workflow wurde anschließend korrigiert, weil der PowerShell-Ausdruck
  die anderen Zeilen der Versionsausgabe als fehlgeschlagenen SQLite-Nachweis gewertet hatte.
- Der GitLab-Job `deploy_demo` übernimmt das portabel installierte Paket aus `package`.
  Der GitHub-CSV-Job führte dieselbe Paket-Demo erfolgreich aus. Der
  [Demo-Prüfbericht](https://github.com/Nuubbb56/NetWatch6/actions/runs/47788336160/artifacts/16046052410)
  enthält drei erfolgreiche HTTP-Prüfungen mit je sechs simulierten Geräten sowie Dashboard,
  Status-JSON, Messhistorie und Laufzeitlog.
- Die Windows-Ausführungssperre gilt weiterhin für den lokalen finalen C++-Testlauf.
  Der Aufruf des GitLab-Jobs setzt ein GitLab-Projekt und einen Runner voraus.
