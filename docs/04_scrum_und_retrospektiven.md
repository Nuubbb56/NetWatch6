# NetWatch6 – Scrum, Board und Retrospektiven

## 1. Vorgehensmodell

Kimi, Linus und Julius arbeiten an NetWatch6. Der Abgabetermin ist der **17.12.2026**. Der konkrete Plan bis dahin steht in [BOARD.md](../BOARD.md) und folgt dem Wochenrhythmus aus dem Aufgabenblatt. Die vier Entwicklungsabschnitte weiter unten dienen als fachliche Gliederung.

Das Team setzt keine festen Scrum-Rollen ein. Git ist dem Team bekannt. Planning Poker und Story Points werden im Team nicht verwendet. Durchgeführte Sprints und Team-Retrospektiven wurden nicht gemeldet. Der tatsächliche Ablauf weicht damit von Teilen des Aufgabenblatts ab.

Der technische Ist-Stand umfasst CSV-Konfiguration, reale oder simulierte IPv6-Pings, eine stateless Bewertung mit `HEALTHY`, `WARNING`, `CRITICAL`, `OFFLINE` und `UNKNOWN`, über `--jobs` begrenzte parallele Messungen, CSV-Standardpersistenz, optionales SQLite, HTML und JSON, Logging sowie 11 Tests im CSV- beziehungsweise 12 Tests im SQLite-Build. Fehlerschwellen, ein langlebiger Worker-Pool und ein dauerhaft betriebener HTTP-Dienst gehören ins Product Backlog.

## 2. Rollen-Template

Die Rollenbeschreibungen erläutern, wer diese Aufgaben in einem formell organisierten Scrum-Projekt übernehmen könnte. Für NetWatch6 schlägt das Board Zuständigkeiten pro Aufgabe vor. Sie sind bis zur Abstimmung im Team unverbindlich.

| Rolle | Name | Verantwortung | Entscheidungsrecht | Vertretung |
|---|---|---|---|---|
| Product Owner | `<NAME>` | Vision, Reihenfolge des Product Backlogs, Akzeptanz | Priorität und fachliche Abnahme | `<NAME>` |
| Scrum Master | `<NAME>` | Prozess, Moderation, Hindernisse, Timeboxes | Prozess innerhalb Scrum-Rahmen | `<NAME>` |
| Entwickler/in C++ | `<NAME>` | Architektur, Implementierung, Unit-Tests | technische Umsetzung im Team | `<NAME>` |
| Netzwerk-Verantwortliche/r | `<NAME>` | IPv6-Plan, VLANs, Cisco-Konfiguration, Labortests | technische Netzdetails im vereinbarten Rahmen | `<NAME>` |
| Qualität/Tests | `<NAME>` | Testentwurf, Nachweise, Fehlertracking | Freigabeempfehlung | `<NAME>` |
| Dokumentation/Demo | `<NAME>` | Betriebsunterlagen, Diagramme, Präsentation | Dokumentationsstruktur | `<NAME>` |
| Auftraggebende Lehrkraft | `<NAME>` | Rahmen, Feedback, Bewertung | finale schulische Abnahme | – |

### Working Agreement

- Wir pflegen Board und Entscheidungen spätestens am Ende jeder Arbeitseinheit.
- Blockaden werden am selben Tag sichtbar gemacht.
- „Done“ bedeutet die gemeinsame Definition of Done, nicht nur „Code geschrieben“.
- Kritik richtet sich an Arbeitsergebnisse und Prozesse, nicht an Personen.
- Secrets, echte Passwörter und private Schlüssel gehören weder in Git noch in Screenshots.
- Bei Uneinigkeit dokumentieren wir Optionen, Entscheidung und Begründung kurz im Decision Log.

## 3. Scrum-Artefakte

### Product Backlog

Enthält priorisierte Storys, Fehler und technische Aufgaben. Jede Story besitzt Nutzen, Akzeptanzkriterien, Priorität, Schätzung und erkennbare Abhängigkeiten. Der Product Owner ordnet, das gesamte Team verfeinert.

### Sprint Backlog

Enthält Sprintziel, ausgewählte Storys und notwendige Aufgaben. Das Entwicklungsteam passt Aufgaben im Sprint an, ohne das Sprintziel heimlich zu ändern.

### Inkrement

Das Inkrement ist gebaut, getestet, dokumentiert und vorführbar. Unfertige Arbeit wird nicht als Teil des Inkrements ausgewiesen.

### Decision Log

| Datum | Entscheidung | Optionen | Begründung | Folgen / Reviewdatum |
|---|---|---|---|---|
| `<JJJJ-MM-TT>` | `<ENTSCHEIDUNG>` | `<A / B / C>` | `<WARUM>` | `<FOLGE>` |

## 4. Board

Empfohlener Workflow:

```text
Product Backlog → Ready → In Arbeit → Review → Test/Abnahme → Done
                           ↘ Blockiert ↗
```

| Spalte | Eintritt | Austritt |
|---|---|---|
| Product Backlog | Idee oder Anforderung erfasst | priorisiert und ausreichend verfeinert |
| Ready | Nutzen, Akzeptanzkriterien, Testidee und Abhängigkeiten klar | in Sprint gezogen und Verantwortung übernommen |
| In Arbeit | aktive Umsetzung begonnen | Code, Tests und Dokumentation für Review bereit |
| Review | Änderung klein genug und selbst geprüft | Review-Kommentare bearbeitet |
| Test/Abnahme | Build und Review erfolgreich | Akzeptanzkriterien und DoD erfüllt |
| Done | vollständig abgeschlossen | bleibt als Nachweis geschlossen |
| Blockiert | konkrete Blockade mit Eigentümer/in erfasst | nächste Aktion erfolgt und Blockade beseitigt |

### Work-in-Progress-Limits

- `In Arbeit`: höchstens eine aktive Story pro entwickelnder Person.
- `Review`: höchstens zwei offene Storys für das gesamte kleine Team.
- Blockierte Arbeit zählt weiterhin zum WIP und wird nicht durch neue Arbeit verdeckt.

### Karten-Template

```markdown
ID / Titel:
Als ... möchte ich ..., damit ...

Akzeptanzkriterien:
- Gegeben ..., wenn ..., dann ...

Priorität: P1/P2/P3
Schätzung: ... SP
Abhängigkeiten:
Testidee:
Verantwortlich:
Review durch:
Links/Nachweise:
```

## 5. Schätzung und Planung

### Git als Planungswerkzeug

Die Karten haben feste IDs wie `CI-01` und `QA-01`. Im vorgesehenen Arbeitsablauf verweist eine Commit-Nachricht auf die Karte. `git status` zeigt anstehende Änderungen, `git diff` zeigt deren Inhalt und `git log --oneline` macht abgeschlossene Änderungen nachvollziehbar. Der lokale Erstcommit `689aad4` hält den Abgabestand fest. Die versionierten Dateien dienen als Liste für das ZIP, damit darin sowohl der Code als auch die Dokumentation und die versteckten CI-Dateien landen. Priorität, Termine und Aufgabenverantwortung bleiben auf dem Board. Ein dokumentiertes Teamurteil zur Anwendung liegt noch nicht vor.

### Story Points als theoretische Option

Geschätzt wird relativer Gesamtaufwand aus Komplexität, Menge und Unsicherheit, nicht die exakte Dauer. Verwendet wird die Fibonacci-nahe Reihe:

`1, 2, 3, 5, 8, 13`

- `1`: sehr klein, bekannt, kaum Risiko,
- `3`: überschaubar mit wenigen Randfällen,
- `5`: mehrere Schritte oder eine relevante technische Unsicherheit,
- `8`: groß/unsicher; möglichst schneiden,
- `13`: zu groß für einen Sprint und vor der Planung zu zerlegen.

### Planning Poker

1. Product Owner erklärt Nutzen und Akzeptanzkriterien.
2. Team stellt Verständnisfragen.
3. Alle wählen verdeckt einen Wert.
4. Höchste und niedrigste Schätzung begründen ihre Sicht.
5. Offene Annahmen werden geklärt, dann wird erneut geschätzt.
6. Der Teamwert und wesentliche Annahmen werden dokumentiert.

Die erste Sprintkapazität wird vorsichtig geplant. Ab Sprint 2 dient die tatsächlich „Done“ erreichte Velocity nur als Planungshilfe, niemals als Leistungskennzahl für einzelne Personen.

### Story-Schnitt

Große Storys werden vertikal nach Nutzwert geschnitten, zum Beispiel:

- zuerst validierte Geräte- und Metrik-CSV,
- anschließend reale und simulierte Einzelprüfungen mit Snapshot-Status,
- anschließend periodische Ausführung, CSV-Historie und statisches Dashboard,
- SQLite als optionales Backend und weitere Probe-Arten erst nach der funktionierenden Kernstrecke.

## 6. Scrum-Ereignisse und Timeboxes

| Ereignis | Vorschlag | Ergebnis |
|---|---:|---|
| Sprint Planning | 60–90 Minuten | Sprintziel, ausgewählte Storys, erster Arbeitsplan |
| Daily Scrum | 10–15 Minuten je Arbeitstag | gemeinsamer Tagesplan und sichtbare Blockaden |
| Backlog Refinement | 30–45 Minuten pro Woche | verständliche, geschätzte Ready-Storys |
| Sprint Review | 45–60 Minuten | Live-Demo, Feedback, angepasster Backlog |
| Retrospektive | 45–60 Minuten | ein bis zwei konkrete Verbesserungsmaßnahmen |

Das Daily ist kein Statusbericht an die Lehrkraft. Leitfragen: Was bringt uns heute dem Sprintziel näher? Was blockiert? Müssen wir gemeinsam neu planen?

## 7. Sprintstruktur für NetWatch6

| Sprint | Ziel | Review-Demo | Qualitätsfokus |
|---|---|---|---|
| 1 – Fundament | Bauen sowie Geräte- und Metrikdaten validieren | gültige CSV und verständliche Negativfälle | CMake, IPv6-/CSV-/Loader-Tests |
| 2 – Messung | reale und simulierte IPv6-Probe mit aktueller Bewertung | `SystemPingProbe`, reproduzierbare Simulation, fünf Statuswerte | shell-freier Prozessstart, Fehlerklassifikation |
| 3 – Produktlauf | Zyklen, CSV-Historie, Log und statisches Dashboard | `--simulate --once`, erzeugte CSV und HTML-Datei | Escaping, UTC, kontrollierter Zyklus |
| 4 – Härtung | optionales SQLite und nachweisbare Qualität | `--version`, 11/11 CSV- oder 12/12 SQLite-Tests, Betriebsdemo | Plattformbuilds, Review, Dokumentkonsistenz |

Eine mehrzyklische Fehlversuchs-/Recovery-Logik ist in dieser Sprintstruktur nicht als erledigt eingeplant. Sie wird als eigenständige spätere Story geschätzt.

## 8. Retrospektiven

Retrospektiven untersuchen den Arbeitsprozess. Sie sind kein Raum zur Schuldzuweisung. Persönliche Aussagen bleiben im Team; Maßnahmen und Prozessentscheidungen werden dokumentiert.

### Technischer Rückblick vom 30.11.2026

Die vorhandene Packet-Tracer-Datei belegt vier erfolgreiche IPv6-Pingreihen. Die Windows-Ausführungsrichtlinie blockiert auf dem verwalteten Rechner die selbst erstellte EXE. Das ZIP enthielt zunächst eine ältere Auswahl an Projektdateien. Zwei Maßnahmen folgen daraus. Vor der Abgabe gleicht das Team ZIP und Arbeitsordner ab. Für einen praktischen Lauf nutzt es eine ausdrücklich freigegebene Umgebung, falls eine verfügbar ist. Dieser Rückblick beruht auf den Projektdateien und bisherigen Prüfergebnissen. Eine gemeinsame Team-Retrospektive ist weiterhin offen.

### Template A – Start / Stop / Continue

```markdown
# Retrospektive Sprint <N> – <DATUM>

## Check-in (eine Zahl 1–5 + ein Satz)
- Wie gut konnten wir das Sprintziel gemeinsam verfolgen?

## Start
- Was sollten wir ab dem nächsten Sprint beginnen?

## Stop
- Was kostet Zeit oder Qualität und sollte enden?

## Continue
- Was hat gut funktioniert und soll bleiben?

## Auswahl
- Wichtigster Punkt (Dot Voting):

## Maßnahmen (maximal zwei)
| Maßnahme | Verantwortlich | Fällig | Erfolg messbar an |
|---|---|---|---|
| ... | ... | ... | ... |

## Rückblick auf alte Maßnahmen
- Erledigt / Wirkung / nächste Entscheidung:
```

### Template B – 4Ls

```markdown
# 4Ls-Retrospektive Sprint <N> – <DATUM>

## Liked – Das gefiel uns
- ...

## Learned – Das haben wir gelernt
- ...

## Lacked – Das hat gefehlt
- ...

## Longed for – Das hätten wir gebraucht
- ...

## Muster und Ursachen
- Beobachtung:
- vermutete Ursache:
- von uns beeinflussbar: ja/nein/teilweise

## Experiment für den nächsten Sprint
- Hypothese:
- konkrete Änderung:
- Messgröße:
- Verantwortlich:
- Review im nächsten Retro:
```

### Sprintbezogene Leitfragen

**Nach Sprint 1 – Fundament**

- Waren Toolchain und unterstützte Plattform früh genug eindeutig?
- Welche Konfigurationsregeln waren missverständlich?
- Konnte jedes Teammitglied das Projekt selbst bauen?

**Nach Sprint 2 – Monitoring**

- War die Entscheidung „Betriebssystem-Ping ohne Shell“ auf allen Zielplattformen beherrschbar?
- Ist die über `--jobs` begrenzte Batch-Parallelität für den vereinbarten Umfang ausreichend?
- Welche IPv6-/Berechtigungsannahme hat uns überrascht?
- Unterscheiden die Statusregeln lokale Infrastrukturfehler zuverlässig von `OFFLINE`?

**Nach Sprint 3 – Persistenz**

- Enthalten CSV-Historie und statisches Dashboard dieselbe Datenbedeutung?
- Ist der vollständige, aber speicherschonend streamende Scan der CSV-Historie für den vereinbarten Datenumfang vertretbar?
- Wo entstanden Wartezeiten in Review oder Test?
- Sind Logs hilfreich, ohne sensible Informationen zu enthalten?

**Nach Sprint 4 – Härtung**

- Wurde SQLite korrekt als optionales Feature statt als Voraussetzung behandelt?
- Welche Lücken der 11 CSV- beziehungsweise 12 SQLite-Tests müssen als Nächstes geschlossen werden, besonders CLI, echter Ping, SQLite-Fehlerpfade und Signale?
- Welche Qualitätsmaßnahme hat tatsächlich Fehler gefunden?
- Könnte eine neue Person NetWatch6 anhand der Unterlagen betreiben?
- Was würden wir in einer Version 2.0 zuerst anders organisieren?

### Maßnahmen-Backlog

| Retro | Problem/Beobachtung | Maßnahme | Eigentümer/in | Termin | Messkriterium | Status |
|---|---|---|---|---|---|---|
| Sprint `<N>` | `<TEXT>` | `<KLEINES EXPERIMENT>` | `<NAME>` | `<DATUM>` | `<ZAHL/BEOBACHTUNG>` | offen |

Eine Maßnahme soll klein, durch das Team beeinflussbar und im nächsten Sprint überprüfbar sein. Ohne Eigentümer/in und Termin ist sie nur ein Wunsch.

## 9. Scrum im Vergleich zu Wasserfall und V-Modell

| Kriterium | Scrum | Wasserfall | V-Modell |
|---|---|---|---|
| Ablauf | iterativ und inkrementell | sequenzielle Phasen | spezifizierte Entwicklungsstufen mit zugeordneten Teststufen |
| Änderbarkeit | hoch; Backlog kann zwischen Sprints neu geordnet werden | Änderungen nach früher Phase teuer | Änderungen kontrolliert, oft dokumentationsintensiv |
| Feedback | mindestens jedes Sprintende am Inkrement | häufig spät nach Umsetzung | Reviews und Tests geplant, Gesamtnutzen oft später sichtbar |
| Planung | detailliert für aktuellen Sprint, grob für später | früh möglichst vollständig | systematisch entlang definierter Produkte/Prüfungen |
| Testbezug | Test und DoD in jeder Story | Test häufig spätere Phase | besonders klare Zuordnung von Spezifikation und Test |
| Dokumentation | „so viel wie nötig“, muss aktiv in DoD stehen | umfangreiche Phasendokumente | formalisierte Produkte und Nachweise |
| Eignung NetWatch6 | gut bei lernendem Team und technischen Unsicherheiten | nur bei sehr stabilen Anforderungen | gut für Testsystematik und nachvollziehbare Abnahme |

### Begründete Wahl

Für NetWatch6 ist Scrum sinnvoll, weil Probe-Technik, Rechte und IPv6-Laborzugriff Unsicherheiten enthalten. Nach jedem Sprint ist ein kleines Ergebnis vorführbar, und Rückmeldung kann noch wirksam werden.

Aus dem V-Modell werden bewusst nützliche Elemente übernommen:

- Anforderungen werden mit Abnahmetests verknüpft.
- Architekturbausteine erhalten passende Integrationsprüfungen.
- Fachliche Anforderungen erhalten System-/E2E-Tests.
- Testplanung beginnt gleichzeitig mit der Anforderung.

Das ist kein beliebiger Mischprozess: Scrum steuert die iterative Arbeit, während Traceability und Teststufen die Qualität strukturieren. Ein reiner Wasserfall wäre nur dann vorzuziehen, wenn Anforderungen, Zielplattform, Netz und Abnahme von Beginn an vollständig stabil wären.

## 10. Kennzahlen mit Augenmaß

Sinnvolle Teamkennzahlen sind Durchlaufzeit, Alter blockierter Karten, Anteil ungeplanter Arbeit und erreichte Sprintziele. Story Points und Anzahl Commits sind keine Personenleistungskennzahlen. Die wichtigste Frage bleibt, ob ein nutzbares, qualitativ abgesichertes Inkrement entstanden ist.
