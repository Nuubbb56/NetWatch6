# NetWatch6 – LF9-IPv6-Plan für HH, HL, B und M

## 1. Zweck und wichtige Anpassungshinweise

Dieses Dokument enthält den allgemeinen Plan und weiterführende **Vorlagen** für ein IPv6-Labornetz mit HH = Hamburg, HL = Lübeck, B = Berlin und M = München. Eine konkret gebaute und getestete Packet-Tracer-Datei liegt jetzt unter [`../NetWatch6-IPv6.pkt`](../NetWatch6-IPv6.pkt); ihre tatsächlich verwendeten Ports und VLANs stehen in [`../packet_tracer/README.md`](../packet_tracer/README.md). Für die `.pkt` ist diese konkrete Belegung maßgeblich. Falls die Kürzel im Auftrag anders definiert sind, müssen die Bezeichnungen angepasst werden.

> **Vor dem Einsatz zwingend anpassen:** konkrete Router-/Switch-Modelle, Interface-Namen, Portbelegung, Standortbezeichnungen, produktive IPv6-Präfixe, SSH-Benutzernamen, Passwörter/Secrets, Schlüssel, VLAN-Bedarf und Next-Hop-Adressen. Die Befehle sind eine Cisco-IOS-nahe Vorlage und müssen gegen das tatsächlich verwendete Gerät beziehungsweise Packet-Tracer-Modell geprüft werden.

`2001:db8::/32` ist ausschließlich für Dokumentation reserviert und darf nicht als produktiv geroutetes Präfix eingesetzt werden. Die ULA-Adressen sind lokale Beispielwerte und müssen bei Zusammenführung mit anderen Netzen auf Kollisionen geprüft beziehungsweise neu erzeugt werden.

Der Adressplan ist mit der vorhandenen `config/devices.csv` vereinheitlicht: Innerhalb von `2001:db8:8::/48` kodiert das vierte Hextett Standort und VLAN. Die ersten beiden Ziffern stehen für den Standort (`10`, `20`, `30`, `40`), die letzten beiden für die VLAN-ID. Weitere Einträge in diesem Dokument sind geplante Netzerweiterungen und noch keine NetWatch6-Ziele.

## 2. Topologieannahme

- HH ist der zentrale Hub-Standort.
- HL, B und M sind über je ein geroutetes IPv6-Transportnetz mit HH verbunden.
- An jedem Standort existieren dieselben logischen VLANs.
- Inter-VLAN-Routing erfolgt in der Vorlage per Router-on-a-Stick. Bei Layer-3-Switches wird das Prinzip auf SVIs übertragen.
- NetWatch6 läuft auf einer Management-Station in VLAN 40 und prüft freigegebene Router-, Switch- und Serveradressen.
- Das Transportnetz verwendet ULA; die Standort-LANs verwenden im Beispiel Dokumentations-GUA.

```mermaid
flowchart LR
    HL[Standort HL\n2001:db8:8:2000::/56]
    B[Standort B\n2001:db8:8:3000::/56]
    M[Standort M\n2001:db8:8:4000::/56]
    HH[Standort HH / Hub\n2001:db8:8:1000::/56]

    HH ---|fd42:6e65:7477:1::/64| HL
    HH ---|fd42:6e65:7477:2::/64| B
    HH ---|fd42:6e65:7477:3::/64| M
```

## 3. Präfixkonzept

### Standortpräfixe

Gesamtpräfix für das reine Dokumentationsbeispiel: `2001:db8:8::/48`. Jeder Standort erhält daraus ein `/56`.

| Standort | Standort-ID | Standortpräfix `/56` | Beispiel für VLAN 10 |
|---|---:|---|---|
| HH | `10` | `2001:db8:8:1000::/56` | `2001:db8:8:1010::/64` |
| HL | `20` | `2001:db8:8:2000::/56` | `2001:db8:8:2010::/64` |
| B | `30` | `2001:db8:8:3000::/56` | `2001:db8:8:3010::/64` |
| M | `40` | `2001:db8:8:4000::/56` | `2001:db8:8:4010::/64` |

Das vierte Hextett kombiniert Standort und VLAN. Beispiel: Standort HH (`10`) und VLAN 20 ergeben `2001:db8:8:1020::/64`.

### VLAN-Konzept

| VLAN | Name | Zweck | Adressvergabe | NetWatch6-Relevanz |
|---:|---|---|---|---|
| 10 | `MGMT` | Management von Router/Switch/AP | statisch | Infrastrukturziele |
| 20 | `CLIENTS` | Arbeitsplatz-/Schulungsclients | SLAAC oder DHCPv6 nach Auftrag | optional ausgewählte Testclients |
| 30 | `SERVERS` | lokale Server/Dienste | statisch oder reserviert | zentrale Dienstziele |
| 40 | `MONITORING` | NetWatch6 und Betriebswerkzeuge | statisch | Management-Station |
| 99 | `PARKING` | ungenutzte Ports / keine Nutzdaten | keine regulären Hosts | nicht überwachen |

VLAN 99 ist in dieser Vorlage kein produktives Native VLAN. Trunks sollten ein bewusst gewähltes, unbenutztes Native VLAN verwenden und nur benötigte VLANs erlauben. Die konkrete Sicherheitsvorgabe der verwendeten Switches hat Vorrang.

## 4. Vollständiger VLAN-Adressplan

Grundregeln je LAN:

- jedes VLAN erhält ein `/64`,
- Router-/SVI-Gateway: `::1`,
- Management-Switch, falls verwaltbar: typischerweise `::2`,
- NetWatch6 beziehungsweise Infrastrukturserver: ab `::10`,
- keine manuelle Verkleinerung von Client-LANs unter `/64`.

| Standort | VLAN | Präfix | Gateway | Vorschlag Infrastruktur |
|---|---:|---|---|---|
| HH | 10 | `2001:db8:8:1010::/64` | `2001:db8:8:1010::1` | aktueller Router |
| HH | 20 | `2001:db8:8:1020::/64` | `2001:db8:8:1020::1` | aktueller Client `::10` |
| HH | 30 | `2001:db8:8:1030::/64` | `2001:db8:8:1030::1` | Server ab `::10` geplant |
| HH | 40 | `2001:db8:8:1040::/64` | `2001:db8:8:1040::1` | Management-Station geplant |
| HH | 99 | `2001:db8:8:1099::/64` | optional `::1` | keine Endgeräte |
| HL | 10 | `2001:db8:8:2010::/64` | `2001:db8:8:2010::1` | aktueller Router |
| HL | 20 | `2001:db8:8:2020::/64` | `2001:db8:8:2020::1` | aktueller Client `::10` |
| HL | 30 | `2001:db8:8:2030::/64` | `2001:db8:8:2030::1` | Server ab `::10` geplant |
| HL | 40 | `2001:db8:8:2040::/64` | `2001:db8:8:2040::1` | Management/Werkzeug geplant |
| HL | 99 | `2001:db8:8:2099::/64` | optional `::1` | keine Endgeräte |
| B | 10 | `2001:db8:8:3010::/64` | `2001:db8:8:3010::1` | Management/Router geplant |
| B | 20 | `2001:db8:8:3020::/64` | `2001:db8:8:3020::1` | Clients via SLAAC/DHCPv6 |
| B | 30 | `2001:db8:8:3030::/64` | `2001:db8:8:3030::1` | aktueller Server `::10` |
| B | 40 | `2001:db8:8:3040::/64` | `2001:db8:8:3040::1` | Management/Werkzeug geplant |
| B | 99 | `2001:db8:8:3099::/64` | optional `::1` | keine Endgeräte |
| M | 10 | `2001:db8:8:4010::/64` | `2001:db8:8:4010::1` | Management/Router geplant |
| M | 20 | `2001:db8:8:4020::/64` | `2001:db8:8:4020::1` | Clients via SLAAC/DHCPv6 |
| M | 30 | `2001:db8:8:4030::/64` | `2001:db8:8:4030::1` | aktueller Server `::10` |
| M | 40 | `2001:db8:8:4040::/64` | `2001:db8:8:4040::1` | Management/Werkzeug geplant |
| M | 99 | `2001:db8:8:4099::/64` | optional `::1` | keine Endgeräte |

## 5. ULA-Transport und Loopbacks

Lokales Transport-Gesamtpräfix der Vorlage: `fd42:6e65:7477::/48`.

| Verbindung | Präfix | HH-Seite | Außenstelle |
|---|---|---|---|
| HH ↔ HL | `fd42:6e65:7477:1::/64` | `fd42:6e65:7477:1::1` | `fd42:6e65:7477:1::2` |
| HH ↔ B | `fd42:6e65:7477:2::/64` | `fd42:6e65:7477:2::1` | `fd42:6e65:7477:2::2` |
| HH ↔ M | `fd42:6e65:7477:3::/64` | `fd42:6e65:7477:3::1` | `fd42:6e65:7477:3::2` |

Optionale Router-Loopbacks für stabile Monitoring-Ziele:

| Router | Loopback `/128` |
|---|---|
| R-HH | `fd42:6e65:7477:ffff::10/128` |
| R-HL | `fd42:6e65:7477:ffff::20/128` |
| R-B | `fd42:6e65:7477:ffff::30/128` |
| R-M | `fd42:6e65:7477:ffff::40/128` |

ULA-Präfixe werden nicht ins öffentliche Internet geroutet. Für ein reales Organisationsnetz sollte die Global-ID nach dem vorgesehenen ULA-Verfahren ausreichend zufällig erzeugt und auf Kollision geprüft werden; `fd42:6e65:7477::/48` bleibt hier ein merkbarer Laborplatzhalter.

## 6. Router-on-a-Stick-Vorlage

Die folgenden Blöcke sind **keine fertige Copy-and-paste-Konfiguration**. `<LAN-INTERFACE>`, `<WAN-INTERFACE>`, VLANs und Adressen sind pro Gerät zu ersetzen. Einige Packet-Tracer-Geräte unterstützen nicht jeden Befehl.

### Beispiel R-HH: LAN-Subinterfaces

```text
configure terminal
 ipv6 unicast-routing
 ! WICHTIG: GigabitEthernet0/0 an tatsächliches LAN-Interface anpassen
 interface GigabitEthernet0/0
  description Trunk-zum-Switch-HH
  no shutdown
 !
 interface GigabitEthernet0/0.10
  encapsulation dot1Q 10
  description VLAN10-MGMT-HH
  ipv6 address 2001:db8:8:1010::1/64
 !
 interface GigabitEthernet0/0.20
  encapsulation dot1Q 20
  description VLAN20-CLIENTS-HH
  ipv6 address 2001:db8:8:1020::1/64
 !
 interface GigabitEthernet0/0.30
  encapsulation dot1Q 30
  description VLAN30-SERVERS-HH
  ipv6 address 2001:db8:8:1030::1/64
 !
 interface GigabitEthernet0/0.40
  encapsulation dot1Q 40
  description VLAN40-MONITORING-HH
  ipv6 address 2001:db8:8:1040::1/64
 !
 interface Loopback0
  description Stabiles-Monitoringziel-R-HH
  ipv6 address fd42:6e65:7477:ffff::10/128
end
```

Für HL, B und M werden die Präfixe aus dem Adressplan eingesetzt. Wenn stattdessen ein Layer-3-Switch routet, sind `interface vlan <ID>` und die dort verfügbaren Routingfunktionen zu verwenden.

### Beispiel Transportinterfaces

```text
! R-HH Richtung HL – Interfacebezeichnung anpassen
interface Serial0/0/0
 description WAN-HH-nach-HL
 ipv6 address fd42:6e65:7477:1::1/64
 no shutdown

! R-HL Richtung HH – Interfacebezeichnung anpassen
interface Serial0/0/0
 description WAN-HL-nach-HH
 ipv6 address fd42:6e65:7477:1::2/64
 no shutdown
```

Bei seriellen Packet-Tracer-Verbindungen muss nur auf der tatsächlich als DCE erkannten Seite eine passende `clock rate` gesetzt werden. Bei Ethernet-Transport entfällt dies. Der Interface-Status wird vor Routingtests geprüft.

## 7. Statische IPv6-Routen

### Hub R-HH

```text
configure terminal
 ! Zielpräfix HL über direkten ULA-Next-Hop
 ipv6 route 2001:db8:8:2000::/56 fd42:6e65:7477:1::2
 ipv6 route fd42:6e65:7477:ffff::20/128 fd42:6e65:7477:1::2

 ! Zielpräfix B
 ipv6 route 2001:db8:8:3000::/56 fd42:6e65:7477:2::2
 ipv6 route fd42:6e65:7477:ffff::30/128 fd42:6e65:7477:2::2

 ! Zielpräfix M
 ipv6 route 2001:db8:8:4000::/56 fd42:6e65:7477:3::2
 ipv6 route fd42:6e65:7477:ffff::40/128 fd42:6e65:7477:3::2
end
```

### Außenstelle HL

```text
configure terminal
 ipv6 route 2001:db8:8:1000::/56 fd42:6e65:7477:1::1
 ipv6 route 2001:db8:8:3000::/56 fd42:6e65:7477:1::1
 ipv6 route 2001:db8:8:4000::/56 fd42:6e65:7477:1::1
 ipv6 route fd42:6e65:7477:ffff::/64 fd42:6e65:7477:1::1
end
```

### Außenstelle B

```text
configure terminal
 ipv6 route 2001:db8:8:1000::/56 fd42:6e65:7477:2::1
 ipv6 route 2001:db8:8:2000::/56 fd42:6e65:7477:2::1
 ipv6 route 2001:db8:8:4000::/56 fd42:6e65:7477:2::1
 ipv6 route fd42:6e65:7477:ffff::/64 fd42:6e65:7477:2::1
end
```

### Außenstelle M

```text
configure terminal
 ipv6 route 2001:db8:8:1000::/56 fd42:6e65:7477:3::1
 ipv6 route 2001:db8:8:2000::/56 fd42:6e65:7477:3::1
 ipv6 route 2001:db8:8:3000::/56 fd42:6e65:7477:3::1
 ipv6 route fd42:6e65:7477:ffff::/64 fd42:6e65:7477:3::1
end
```

Alternativ können Außenstellen eine sorgfältig geprüfte zusammengefasste Route zum Hub erhalten. Explizite Routen sind in der Lernumgebung leichter nachvollziehbar. Eine Default-Route sollte nur eingesetzt werden, wenn der Hub tatsächlich der vorgesehene Weg für sämtlichen unbekannten IPv6-Verkehr ist.

Wenn ein Next-Hop eine Link-Local-Adresse ist, verlangen Cisco-Plattformen typischerweise zusätzlich das Ausgangsinterface. Die genaue Syntax ist plattformabhängig, zum Beispiel:

```text
ipv6 route <ZIELPRAEFIX>/<LAENGE> <AUSGANGSINTERFACE> <LINK-LOCAL-NEXT-HOP>
```

## 8. Layer-2-Switch-Vorlage

```text
configure terminal
 vlan 10
  name MGMT
 vlan 20
  name CLIENTS
 vlan 30
  name SERVERS
 vlan 40
  name MONITORING
 vlan 99
  name PARKING
 !
 ! Uplink-Port und unterstützte Syntax unbedingt anpassen
 interface GigabitEthernet0/1
  description Trunk-zum-Router
  switchport mode trunk
  switchport trunk allowed vlan 10,20,30,40
 !
 ! Beispiel eines Clientports – Portbereich anpassen
 interface FastEthernet0/2
  description Beispiel-Client
  switchport mode access
  switchport access vlan 20
  spanning-tree portfast
 !
 ! Ungenutzter Beispielport – niemals blind auf aktive Ports anwenden
 interface FastEthernet0/24
  description UNUSED
  switchport mode access
  switchport access vlan 99
  shutdown
end
```

Eine Management-SVI und ihr Default Gateway werden nur passend zum Switchmodell konfiguriert. Bei reinem Layer 2 liegt die Managementadresse in VLAN 10; bei Layer 3 sind Routingrolle und statische Routen separat zu planen.

## 9. SSH-, Passwort- und Banner-Checkliste

### Vorbedingungen

- [ ] Hostname pro Gerät eindeutig, zum Beispiel `R-HH` oder `SW-HL-01`.
- [ ] `ip domain-name <LAB-DOMAIN>` mit der tatsächlich vorgesehenen Labordomain gesetzt.
- [ ] Gerätezeit beziehungsweise NTP ist korrekt, soweit im Modell verfügbar.
- [ ] Managementzugriff ist nur aus dem vorgesehenen Management-/Monitoringnetz erlaubt.

### Zugangsschutz

- [ ] `enable secret <EINZIGARTIGES-SECRET>` gesetzt.
- [ ] Lokaler Adminnutzer mit `username <ADMIN> privilege 15 secret <EINZIGARTIGES-SECRET>` angelegt.
- [ ] **Alle Werte in spitzen Klammern ersetzen; keine Beispiele als echtes Passwort verwenden.**
- [ ] Für jedes Gerät ein einzigartiges, ausreichend langes Secret verwenden und außerhalb der Konfiguration sicher verwalten.
- [ ] Keine Klartextpasswörter in Git, Screenshots, Chat, Packet-Tracer-Beschriftungen oder NetWatch6-Logs speichern.
- [ ] `service password-encryption` höchstens als zusätzliche Verschleierung verstehen; es ersetzt kein starkes `secret` und keinen sicheren Umgang mit Konfigurationen.
- [ ] Ungenutzte lokale Konten und Standardzugänge entfernen/deaktivieren.

### SSHv2

- [ ] RSA-Schlüssel mit der vom Gerät unterstützten angemessenen Länge erzeugen, mindestens nach Schul-/Betriebsvorgabe.
- [ ] SSH Version 2 aktivieren.
- [ ] VTY verwendet lokale Anmeldung und akzeptiert nur SSH, kein Telnet.
- [ ] Inaktivitäts-Timeout und begrenzte Anmeldeversuche setzen.
- [ ] Management-ACL für die vorgesehenen IPv6-Quellen planen und testen, bevor Fernzugriff eingeschränkt wird.

Cisco-IOS-nahe Vorlage:

```text
configure terminal
 hostname <HOSTNAME>
 ip domain-name <LAB-DOMAIN>
 enable secret <ENABLE-SECRET>
 username <ADMIN> privilege 15 secret <ADMIN-SECRET>
 crypto key generate rsa modulus 2048
 ip ssh version 2
 ip ssh time-out 60
 ip ssh authentication-retries 3
 line vty 0 4
  login local
  transport input ssh
  exec-timeout 10 0
end
```

Je nach IOS-/Packet-Tracer-Version unterscheidet sich der Befehl zur RSA-Schlüsselerzeugung oder die maximal unterstützte Länge. Nach dem Erzeugen muss der SSH-Status geprüft werden.

### Warnbanner

- [ ] Bannertext ist von der Organisation/Lehrkraft freigegeben.
- [ ] Er verrät keine Topologie, Softwareversion, internen Ansprechpartner oder Zugangshinweise.
- [ ] Er beschreibt autorisierte Nutzung und mögliche Protokollierung sachlich.

```text
configure terminal
 banner motd #
 Zugriff nur fuer autorisierte Benutzerinnen und Benutzer.
 Nutzung kann protokolliert werden. Unbefugter Zugriff ist untersagt.
 #
end
```

### Zusätzliche Härtung, soweit vom Gerät unterstützt

- [ ] HTTP/HTTPS-Management deaktivieren, wenn nicht benötigt.
- [ ] Ungenutzte Interfaces dokumentiert deaktivieren.
- [ ] Konfigurationsbackup ohne Weitergabe von Secrets geschützt ablegen.
- [ ] Ausschließlich notwendige Managementquellen freigeben.
- [ ] Nach Konfigurationsänderung Zugriff in einer bestehenden Sitzung testen, bevor die letzte Rettungssitzung geschlossen wird.

## 10. Prüf- und Abnahmeplan

### Gerätekonfiguration prüfen

```text
show ipv6 interface brief
show ipv6 route
show ipv6 neighbors
show interfaces trunk
show vlan brief
show ip ssh
show running-config | section line vty
```

Nicht jeder Befehl ist auf jedem Router-/Switchmodell verfügbar.

### Konnektivität schrittweise prüfen

1. Interface ist administrativ und protokollseitig `up`.
2. Direkt verbundener ULA-Next-Hop antwortet auf IPv6-Ping.
3. Lokales VLAN-Gateway antwortet.
4. Falls konfiguriert: Router-Loopback des entfernten Standorts antwortet.
5. Entferntes Server-/Managementziel antwortet.
6. Rückweg ist in `show ipv6 route` vorhanden.
7. SSH funktioniert aus dem freigegebenen Managementnetz und wird aus nicht freigegebenen Netzen abgewiesen.
8. NetWatch6 bewertet die aktuelle Messung als `HEALTHY`, `WARNING`, `CRITICAL`, `OFFLINE` oder `UNKNOWN` und speichert sie standardmäßig in CSV.

NetWatch6 besitzt aktuell keine Fehlversuchs- oder Recovery-Schwelle über mehrere Zyklen. Ein Timeout ergibt für diese Messung `OFFLINE`; ein fehlendes lokales Ping-Werkzeug ergibt `UNKNOWN`.

Für Link-Local-Pings muss das Ausgangsinterface angegeben werden. Für Fehlersuche außerdem Router Advertisement, Neighbor Discovery und IPv6-ACLs beachten; ICMPv6 darf nicht pauschal blockiert werden, da zentrale IPv6-Funktionen davon abhängen.

## 11. Tatsächlich konfigurierte NetWatch6-Ziele

Die Identität ist im aktuellen Datenmodell der case-insensitiv eindeutige Gerätename; eine separate Ziel-ID gibt es nicht.

| `name` | `ipv6` | `location` | `role` | `enabled` |
|---|---|---|---|---|
| `Router-HH` | `2001:db8:8:1010::1` | `Hamburg` | `Router / Management VLAN 10` | `true` |
| `Client-HH-01` | `2001:db8:8:1020::10` | `Hamburg` | `Client VLAN 20` | `true` |
| `Router-HL` | `2001:db8:8:2010::1` | `Luebeck` | `Router / Management VLAN 10` | `true` |
| `Client-HL-01` | `2001:db8:8:2020::10` | `Luebeck` | `Client VLAN 20` | `true` |
| `Server-Berlin` | `2001:db8:8:3030::10` | `Berlin` | `Server VLAN 30` | `true` |
| `Server-Muenchen` | `2001:db8:8:4030::10` | `Muenchen` | `Server VLAN 30` | `true` |

Dies entspricht `config/devices.csv`:

```csv
name,ipv6,location,role,enabled
Router-HH,2001:db8:8:1010::1,Hamburg,Router / Management VLAN 10,true
Client-HH-01,2001:db8:8:1020::10,Hamburg,Client VLAN 20,true
Router-HL,2001:db8:8:2010::1,Luebeck,Router / Management VLAN 10,true
Client-HL-01,2001:db8:8:2020::10,Luebeck,Client VLAN 20,true
Server-Berlin,2001:db8:8:3030::10,Berlin,Server VLAN 30,true
Server-Muenchen,2001:db8:8:4030::10,Muenchen,Server VLAN 30,true
```

Die optionale zweite Datenquelle enthält derzeit nur die beiden Server:

```csv
device,cpu_percent,memory_percent,disk_percent
Server-Berlin,31.5,54.2,42.0
Server-Muenchen,82.0,68.5,71.0
```

Mit den implementierten Grenzwerten wird `Server-Muenchen` bei erreichbarem Ping wegen CPU `82.0` mindestens als `WARNING` eingestuft; bei einer Latenz ab 500 ms wäre das Ergebnis `CRITICAL`. `Server-Berlin` bleibt ohne andere Auffälligkeit `HEALTHY`.

Die ULA-Loopbacks aus Abschnitt 5 sind optionale künftige Infrastrukturziele. Werden sie aufgenommen, müssen sie als zusätzliche Zeilen mit den Pflichtspalten `name,ipv6,location,role,enabled` ergänzt werden. Neue Namen müssen case-insensitiv eindeutig und Adressen vorab routbar sowie freigegeben sein.

Die vorhandenen `2001:db8::/32`-Ziele sind Dokumentations-/Demowerte. Für ein reales Labornetz müssen die Adressen nach tatsächlicher Vergabe und Freigabe ersetzt werden. Ein erreichbarer Router beweist außerdem nicht automatisch, dass ein Dienst im Server-VLAN funktioniert; Router-, Segment- und Dienstziele sind deshalb sinnvoll zu kombinieren.

## 12. Umgesetzter Packet-Tracer-Stand vom 30.09.2026

Das Labor verwendet vier Cisco-2911-Router und fünf 2960-24TT-Switches. Alle LAN-Trunks führen über `Gi0/0` der Router zu `Fa0/1` des jeweiligen Standort-Switches. Die WAN-Verbindungen sind **Ethernet-Trunks** von `Gi0/1` zu `SW-WAN` (`Fa0/1` bis `Fa0/4`); dort trennen die VLANs 101 (HL), 102 (B) und 103 (M) die drei ULA-/64-Strecken. Eine DCE-Seite oder `clock rate` existiert in diesem Aufbau nicht. Auf allen Trunks ist das unbenutzte VLAN **999** als Native VLAN vorgesehen; die ältere allgemeine Vorlage oben verwendet dagegen VLAN 99 als Park-VLAN.

Aktiv als LAN-Subinterfaces sind HH VLAN 10, 20 und 40; HL VLAN 10 und 20; B und M jeweils VLAN 30. Geplante zusätzliche VLANs, Management-SVIs, Router-Loopbacks und Dienste aus den Tabellen oben sind noch nicht alle in der `.pkt` realisiert. Die Endgeräte und ihre Gateways sind in `packet_tracer/README.md` exakt aufgelistet. Die Router- und Switchkonfigurationen sind als `.cfg`-Dateien daneben abgelegt.

Von `PC-HH` wurden `PC-HL`, `PC-MON`, `Server-B` und `Server-M` per IPv6-Ping mit jeweils **4/4 Antworten und 0 % Verlust** erreicht. Damit ist Konnektivität im simulierten Aufbau praktisch belegt. SSHv2, lokale Secrets, Banner, ein abgewiesener Telnet-Versuch und die vollständigen `show`-Ausgaben sind **noch keine geprüften Ergebnisse**. Das Konzept in Abschnitt 9 bleibt dafür Arbeitsgrundlage.

## 13. Änderungs- und Sicherheitsnachweis

Vor Abgabe werden folgende Punkte dokumentiert:

- finale Topologie mit tatsächlichen Interface-Namen,
- finaler Adressplan ohne Platzhalter oder Überschneidungen,
- bereinigte Konfigurationsauszüge ohne Secrets,
- Routingtabellen aller vier Router,
- erfolgreiche und negative Ping-/SSH-Tests,
- mindestens ein NetWatch6-Monitoring-Nachweis je Standort,
- bekannte Packet-Tracer-Abweichungen zur realen Hardware,
- Datum, verantwortliche Person und geprüfte Gerätestände.

Geheimnisse werden im Nachweis geschwärzt oder durch `<REDACTED>` ersetzt. Ein geschwärztes Secret darf nicht aus Metadaten, vorherigen Versionen oder der Repository-Historie rekonstruierbar sein.
