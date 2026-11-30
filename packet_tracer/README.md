# NetWatch6 – konkrete Packet-Tracer-Topologie

Die Datei [`../NetWatch6-IPv6.pkt`](../NetWatch6-IPv6.pkt) wurde in Cisco Packet Tracer 8.2.2 erstellt und am 30.09.2026 praktisch getestet. Sie enthält vier Cisco-2911-Router, fünf 2960-24TT-Switches, drei PCs und zwei Server. Die neun `.cfg`-Dateien in diesem Verzeichnis dokumentieren die importierten Router- und Switch-Konfigurationen. Die Gerätekonfigurationen wurden in Packet Tracer zusätzlich im NVRAM gespeichert.

## Physische und logische Belegung

| Standort / Gerät | Verbindung | VLAN / Port |
|---|---|---|
| Hamburg `R-HH` | `Gi0/0` ↔ `SW-HH` `Fa0/1` | Trunk: 10, 20, 40; Native 999 |
| Hamburg `PC-HH` | ↔ `SW-HH` `Fa0/2` | Access 20 |
| Hamburg `PC-MON` | ↔ `SW-HH` `Fa0/3` | Access 40 |
| Lübeck `R-HL` | `Gi0/0` ↔ `SW-HL` `Fa0/1` | Trunk: 10, 20; Native 999 |
| Lübeck `PC-HL` | ↔ `SW-HL` `Fa0/2` | Access 20 |
| Berlin `R-B` | `Gi0/0` ↔ `SW-B` `Fa0/1` | Trunk: 30; Native 999 |
| Berlin `Server-B` | ↔ `SW-B` `Fa0/2` | Access 30 |
| München `R-M` | `Gi0/0` ↔ `SW-M` `Fa0/1` | Trunk: 30; Native 999 |
| München `Server-M` | ↔ `SW-M` `Fa0/2` | Access 30 |
| WAN `SW-WAN` | `Fa0/1` ↔ `R-HH` `Gi0/1`; `Fa0/2` ↔ `R-HL` `Gi0/1`; `Fa0/3` ↔ `R-B` `Gi0/1`; `Fa0/4` ↔ `R-M` `Gi0/1` | Trunks: 101–103; Native 999 |

Die Ethernet-WAN-Strecken sind durch getrennte VLANs auf `SW-WAN` simuliert. Es gibt hier **keine seriellen DCE-Leitungen** und folglich keine `clock rate`. Die WAN-Switch-Ports tragen die drei VLANs; jeder Außenstellenrouter benutzt nur sein eigenes Dot1Q-Subinterface. Das ist ein Laboraufbau, kein Modell einer realen Provider-WAN-Verschaltung.

| Strecke | VLAN | ULA-/64 | HH | Außenstelle |
|---|---:|---|---|---|
| HH–HL | 101 | `fd42:6e65:7477:1::/64` | `::1` | `::2` |
| HH–B | 102 | `fd42:6e65:7477:2::/64` | `::1` | `::2` |
| HH–M | 103 | `fd42:6e65:7477:3::/64` | `::1` | `::2` |

## Statische Endgeräte-Adressen

| Gerät | IPv6-Adresse | Gateway |
|---|---|---|
| `PC-HH` | `2001:db8:8:1020::10/64` | `2001:db8:8:1020::1` |
| `PC-MON` | `2001:db8:8:1040::10/64` | `2001:db8:8:1040::1` |
| `PC-HL` | `2001:db8:8:2020::10/64` | `2001:db8:8:2020::1` |
| `Server-B` | `2001:db8:8:3030::10/64` | `2001:db8:8:3030::1` |
| `Server-M` | `2001:db8:8:4030::10/64` | `2001:db8:8:4030::1` |

`2001:db8::/32` ist ausschließlich ein Dokumentationspräfix. Die IPv4-Eingabefelder der Endgeräte wurden nicht belegt. Statische IPv6-Routen zwischen den vier Standortpräfixen stehen in den Routerkonfigurationen.

## Praktisch geprüfte Konnektivität

Am 30.09.2026 wurde auf `PC-HH` unter **Desktop → Command Prompt** Folgendes ausgeführt:

| Befehl | Ergebnis |
|---|---|
| `ping 2001:db8:8:3030::10` (`Server-B`) | 4 gesendet, 4 empfangen, 0 verloren |
| `ping 2001:db8:8:4030::10` (`Server-M`) | 4 gesendet, 4 empfangen, 0 verloren |
| `ping 2001:db8:8:2020::10` (`PC-HL`) | 4 gesendet, 4 empfangen, 0 verloren |
| `ping 2001:db8:8:1040::10` (`PC-MON`) | 4 gesendet, 4 empfangen, 0 verloren |

Die Pings belegen die Erreichbarkeit dieser vier IPv6-Ziele und die erforderlichen Rückwege. Sie belegen weder einen Anwendungsdienst auf den Servern noch SSH-Sicherheit. Das C++-Programm läuft außerhalb Packet Tracers und kann die simulierten Geräte normalerweise nicht direkt erreichen; für dessen Vorführung `--simulate` verwenden.

## Noch offen für die Abnahme

- Auf Routern und Switches SSHv2 mit **teamseitig festgelegten Labor-Secrets**, Banner und ausschließlich SSH auf VTY konfigurieren; positive und negative Anmeldung prüfen. Keine produktiven Zugangsdaten in die `.pkt` oder das Repository schreiben.
- `show vlan brief`, `show interfaces trunk`, `show ipv6 interface brief`, `show ipv6 route` und `show ip ssh` im finalen Zustand als Ausgaben oder Screenshots sichern. Die erfolgreichen Pings ersetzen diese Einzelprüfungen nicht.
- Serverdienste, falls laut Aufgabenblatt gefordert, gezielt aktivieren und separat testen.
- Teamnamen, Verantwortlichkeiten und endgültigen Termin eintragen; die Datei/Board für Team und Lehrkraft freigeben.

Die allgemeine Netz- und Sicherheitsplanung steht in [`../docs/06_lf9_ipv6_plan.md`](../docs/06_lf9_ipv6_plan.md). Bei Abweichungen zwischen dessen *Vorlagen* und diesem realisierten Modell gilt für die `.pkt` die hier angegebene Port- und VLAN-Belegung.
