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

Die vorbereiteten GitHub- und GitLab-Pipelines sind auf frischen Runnern ausführbar, wurden
aber bisher nicht remote gestartet. Nach Aussage des Nutzers genügt der Berufsschule die
theoretische CI-Umsetzbarkeit. Ein zusätzlicher praktischer Testnachweis kann auf einem Rechner
erbracht werden, auf dem lokal gebaute C++-Programme erlaubt sind; im CSV-Build wären 11/11
und im SQLite-Build 12/12 Tests zu erwarten, aber diese Ergebnisse werden hier nicht behauptet.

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
- Der Start des neu erstellten Testprogramms meldete erneut **„Zugriff verweigert“**. Ein Testlauf des neuen Builds und ein GitLab-Demo-Lauf sind weiterhin offen.
