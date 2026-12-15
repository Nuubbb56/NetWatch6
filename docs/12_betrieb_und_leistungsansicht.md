# NetWatch6 im IPv6-Labor

NetWatch6 überwacht Raspberry Pis und weitere Geräte eines IPv6-Labornetzes. Der Monitor sammelt Erreichbarkeit, Antwortzeit und auf dafür eingerichteten Geräten CPU-, RAM- und Datenträgerwerte. Ein C++-Importer speichert die Messungen mit UTC-Zeitstempel in MariaDB. Die Leistungsansicht stellt die aktuellen Werte und deren Zeitverlauf im Browser dar.

## Komponenten und Datenweg

~~~mermaid
flowchart LR
    pi["Überwachte Pis<br/>Node Exporter"]
    router["Router"]
    collect["NetWatch6 · C++<br/>Messung und Bewertung"]
    csv["Messdatei je Quelle<br/>CSV-Warteschlange"]
    import["NetWatch6-MariaDB · C++<br/>Import über Unix-Socket"]
    db[("MariaDB<br/>netwatch6.measurements")]
    export["SQL-Export<br/>live-status.json"]
    browser["NetWatch6 Leistung<br/>Browser"]

    pi -- "HTTP /metrics · TCP 9100 über IPv6" --> collect
    router -- "ICMPv6" --> collect
    collect --> csv --> import --> db --> export
    export -- "HTTP · TCP 8086 über IPv6" --> browser
~~~

| Komponente | Aufgabe | Relevante Dateien |
| --- | --- | --- |
| C++-Monitor | Liest Gerätelisten, fragt Metriken oder Ping-Ziele ab und berechnet den Zustand | [C++-Quellen](../src/), [Pi-Gerätevorlage](../config/pi_devices.example.csv) |
| Kollektor | Startet einen Messzyklus ungefähr alle 30 Sekunden nach Abschluss des vorherigen Laufs und verwaltet die CSV-Warteschlange | [Messdienst und Timer](../deploy/netwatch6-collect/) |
| MariaDB-Importer | Importiert die CSV über den lokalen Unix-Socket mit vorbereiteten INSERT-Anweisungen | [SQL-Schema und Rollen](../sql/mariadb/), [MariaDB-Anleitung](11_mariadb_netzwerkspeicherung.md) |
| Export | Liest pro Kollektor, Messquelle und Gerät den neuesten realen Datensatz und ersetzt die öffentliche JSON-Datei nach erfolgreichem Export atomar | [04_live_status.sql](../sql/mariadb/04_live_status.sql), [publish.sh](../deploy/netwatch6-live/publish.sh) |
| Webdienst | Liefert die Leistungsansicht und den letzten JSON-Export aus seinem lokalen Dokumentverzeichnis aus | [Live-Dashboard](../deploy/netwatch6-live/) |
| Browser | Fragt den JSON-Stand ab, hält Messpunkte für die Diagramme vor und zeigt Zustand und Zeitfenster an | [index.html](../deploy/netwatch6-live/index.html) |

Auf dem DB-Pi laufen Kollektor, Importer, MariaDB, Export und Webdienst. Ein überwachter Client-Pi liefert seine eigenen Metriken und kann das Dashboard zusätzlich im Browser ansehen. Ein Rechner, der nur das Dashboard öffnet, benötigt IPv6, Zugriff auf TCP 8086 und einen Browser.

## Messung, Speicherung und Anzeige

### Messwerte und Status

| Messgröße | Bedeutung | Quelle |
| --- | --- | --- |
| CPU | Auslastung in Prozent aus der Differenz zweier Node-Exporter-Zählerstände | Node Exporter |
| Arbeitsspeicher | Belegung in Prozent anhand des insgesamt und des verfügbar gemeldeten Speichers | Node Exporter |
| Datenträger | Belegung des Root-Dateisystems in Prozent | Node Exporter |
| Antwortzeit | HTTP-Antwortzeit des Node Exporters oder ICMPv6-Ping-Latenz des Routers in Millisekunden | Je Gerät und Probe |
| Zustand | Bewertung durch den Monitor anhand von Erreichbarkeit, Antwortzeit und verfügbaren Metriken | C++-Monitor |

Ein ICMPv6-Gerät wie der Router liefert typischerweise nur Antwortzeit und Erreichbarkeit. Eine fehlende Messgröße wird als `NULL` gespeichert und in der Ansicht mit einem Strich dargestellt. `0 %` ist ein gültiger Messwert. Im Browser wird ein Zustand als **Veraltet** angezeigt, wenn der Messzeitpunkt um mehr als zwei Minuten von der Browserzeit abweicht. Ein vorliegender Messfehler ist am ausgewählten Gerät nachvollziehbar.

### Datenbank, Zeit und Wiederanlauf

- Der eindeutige Schlüssel einer Messzeile besteht aus `collector_id`, `source_kind`, `device_name` und `captured_at_utc`. Beim erneuten Import derselben Zeile wird kein zweiter Datensatz erzeugt.
- Der Kollektor legt vollständige Messdateien unter `/var/lib/netwatch6-collect/pending` ab. Nach erfolgreichem Import wird die jeweilige Datei entfernt. Dateien eines fehlgeschlagenen Imports stehen beim nächsten Lauf zum erneuten Versuch bereit.
- Die Messquellen `NODE_EXPORTER`, `ICMPV6` und `SIMULATION` sind in MariaDB getrennt gekennzeichnet. Die Live-Abfrage berücksichtigt `NODE_EXPORTER` und `ICMPV6`.
- `captured_at` im JSON ist der UTC-Zeitpunkt der einzelnen Messung. `exported_at` ist der UTC-Zeitpunkt, zu dem der SQL-Export erstellt wurde. Die Oberfläche formatiert Zeiten in der lokalen Zeitzone des Browsers.
- Das Betriebssystem des Kollektors benötigt eine korrekte Uhrzeit. Prüft sie nach einem Neustart im isolierten Labornetz besonders dann, wenn Messungen als veraltet erscheinen.

### Live-Leistungsansicht

Links wählt ihr das Gerät und eine Messgröße. Die Mini-Kurven geben einen Überblick über die letzten fünf Minuten. Rechts zeigt das große Diagramm den gewählten Verlauf mit Zeitachse. Mit **5 Min.**, **15 Min.** oder **1 Std.** wechselt ihr den Zeitraum. Beim Zeigen auf einen Messpunkt erscheinen Messzeit und Wert. Durchschnitt und Maximum beziehen sich auf die tatsächlichen Messpunkte im sichtbaren Zeitfenster.

Der Browser fragt `live-status.json` ungefähr alle zehn Sekunden ab. Der Export-Timer veröffentlicht den zuletzt in MariaDB angekommenen Stand ebenfalls ungefähr alle zehn Sekunden. Ein Abruf ohne neue Messung erzeugt keinen weiteren Diagrammpunkt. Fehlende Werte und längere Unterbrechungen bleiben als Lücken sichtbar.

Der Browser baut den Verlauf aus den Messpunkten auf, die er beim Abrufen erhält. Er speichert bis zu einer Stunde im lokalen Browserspeicher, sofern dieser verfügbar ist. Der erste Aufruf in einem frischen Browser beginnt mit der zuletzt veröffentlichten Messung. MariaDB hält den vollständigen Verlauf für eigene SQL-Auswertungen vor.

Öffnet ihr die HTML-Datei als lokale Datei, läuft eine klar gekennzeichnete **Vorschau mit Beispieldaten**. Die auf dem DB-Pi per HTTP bereitgestellte Seite verwendet den JSON-Datenfeed. Bei Verbindungsverlust bleiben zuvor geladene Werte sichtbar und die Verbindung wird als unterbrochen angezeigt.

## Aufbau im Labor

| Verbindung | Verwendung |
| --- | --- |
| DB-Pi → überwachte Pis auf TCP 9100 | Node Exporter auslesen. Gebt den Port gezielt für die IPv6-Adresse des Kollektors frei. |
| DB-Pi → Router per ICMPv6 | Antwortzeit und Erreichbarkeit messen. |
| Browser → DB-Pi auf TCP 8086 | Leistungsansicht und Statusdatei lesen. In der Firewall nur für das vorgesehene Labornetz freigeben. |
| NetWatch6 → MariaDB über Unix-Socket | Messungen schreiben und exportieren. Die Konten `netwatch6_writer` und `netwatch6_reader` haben getrennte Rechte. |
| Admin → Pi per SSH auf TCP 22 | Einrichtung und Diagnose von zugelassenen Verwaltungsrechnern. |

Client- und Server-VLAN benötigen eine IPv6-Route zwischen dem Kollektor und den angebundenen Messzielen. Eine Adresse aus `fe80::/10` funktioniert nur auf dem lokalen Link und benötigt die Schnittstellenkennung, zum Beispiel `fe80::24%eth0`. Für Abfragen über einen Router tragt ihr eine routbare IPv6-Adresse des Labors ein. Ein Client mit wechselnder Adresse braucht nach einer Änderung einen passenden Eintrag in der Geräteliste. Die [IPv6-Netzplanung](06_lf9_ipv6_plan.md) beschreibt VLANs und Adressierung.

### DB-Pi vorbereiten

Die Befehle gelten für einen Linux-Pi mit systemd, CMake, C++17-Compiler, libcurl, MariaDB-Client und Connector/C. Das Live-Dashboard nutzt zusätzlich BusyBox mit `httpd`. Die [MariaDB-Anleitung](11_mariadb_netzwerkspeicherung.md#installation-auf-dem-linux-monitorserver) enthält die Paketliste sowie die Einrichtung von Schema und Linux-Dienstkonten.

1. Baut Monitor und Importer aus dem Repository und installiert sie in `/opt/netwatch6`.

   ~~~sh
   cmake -S . -B build/lab -DNETWATCH6_WITH_PI=ON -DNETWATCH6_WITH_MARIADB=ON
   cmake --build build/lab --parallel
   sudo cmake --install build/lab --prefix /opt/netwatch6
   ~~~

2. Legt die Systemkonten nach der MariaDB-Anleitung einmalig an. Führt dann die SQL-Dateien aus dem Projektstamm aus.

   ~~~sh
   sudo mariadb < sql/mariadb/01_schema.sql
   sudo mariadb < sql/mariadb/02_benutzer_linux.sql
   ~~~

3. Installiert das für den Pi passende Node-Exporter-Programm auf dem DB-Pi unter `/opt/netwatch6/bin/prometheus-node-exporter`. Die Datei muss ausführbar sein. Startet anschließend die Dienste. Ersetzt die Beispieladressen durch die Konfiguration eures Labors.

   ~~~sh
   SERVER_IPV6='2001:db8:30::10'
   ROUTER_IPV6='2001:db8:10::1'

   sudo sh deploy/netwatch6-collect/install.sh "$SERVER_IPV6" labor-db "$ROUTER_IPV6" labor-router
   sudo sh deploy/netwatch6-live/install.sh "$SERVER_IPV6"
   ~~~

   Die Beispieladressen aus `2001:db8::/32` sind für Dokumentation reserviert. Lasst die Routeradresse und den Routernamen bei der Erstinstallation weg, wenn ihr nur den DB-Pi erfassen wollt. Der Kollektor-Installer schreibt seine Gerätelisten neu. Pflegt zusätzliche Geräte danach in der laufenden Konfiguration ein und sichert diese bei einer Neuinstallation.

4. Öffnet im Browser die IPv6-Adresse des DB-Pi in eckigen Klammern mit Port 8086 oder den entsprechenden Labor-DNS-Namen. Für einen direkten Check vom Browser-Rechner ist die Statusdatei unter `/live-status.json` erreichbar.

### Weiteren Raspberry Pi aufnehmen

1. Ermittelt die IPv6-Adresse seines Ethernet-Anschlusses und den verwendeten VLAN-Anschluss. Kontrolliert, ob der Kollektor diese Adresse erreichen kann. Bei DHCPv6 eignet sich eine feste Zuordnung, falls euer Labor-Router das vorsieht.
2. Installiert Node Exporter für die Architektur des Client-Pi. Richtet den Dienst so ein, dass er an seiner Labor-IPv6-Adresse auf TCP 9100 lauscht. Erlaubt an diesem Port den DB-Pi als Quelle.
3. Prüft am DB-Pi zuerst direkt den HTTP-Endpunkt des Clients. Danach ergänzt ihr die Geräteliste `/etc/netwatch6-collect/pi-devices.csv`. Die erste Zeile gehört nur einmal in die Datei. Die folgenden Adressen sind Beispiele.

   ~~~sh
   curl -6 --noproxy '*' -fsS --max-time 6 'http://[2001:db8:20::4]:9100/metrics' -o /dev/null
   sudoedit /etc/netwatch6-collect/pi-devices.csv
   ~~~

   ~~~csv
   name,ipv6,location,role,enabled
   labor-db,2001:db8:30::10,Labor,Datenbankserver,true
   labor-pi01,2001:db8:20::4,Labor,Client 1,true
   ~~~

4. Wartet auf den nächsten Kollektorlauf oder startet ihn gezielt mit `sudo systemctl start netwatch6-collect.service`. Prüft anschließend einen neuen Datensatz in MariaDB und den neuen Geräteeintrag im Dashboard.

### Leistungsansicht auf einem laufenden DB-Pi aktualisieren

Die Webdatei liegt unter `/var/lib/netwatch6-live/public/index.html`. Die Aktualisierung der HTML-Datei erfordert keinen neuen C++-Build. Sichert beim ersten Wechsel die bisherige Ansicht und legt die neue Datei atomar am selben Pfad ab. Führt die Befehle auf dem DB-Pi im Stamm des aktualisierten Repositorys aus.

~~~sh
public=/var/lib/netwatch6-live/public
backup=/var/lib/netwatch6-live/index.previous.html
if ! sudo test -e "$backup"; then
    sudo install -m 0644 "$public/index.html" "$backup"
fi
sudo install -m 0644 deploy/netwatch6-live/index.html "$public/.index.html.new"
sudo mv -f "$public/.index.html.new" "$public/index.html"
~~~

Der laufende Webdienst liefert beim Neuladen die neue HTML-Datei. Der vorherige Stand steht für eine Rückkehr unter `/var/lib/netwatch6-live/index.previous.html` bereit. Ein Push in die Git-Repositories aktualisiert den separat betriebenen DB-Pi nicht automatisch.

## Prüfung und Fehlersuche

### Dienste und Messdaten prüfen

~~~sh
systemctl is-active \
  netwatch6-collect.timer netwatch6-live-export.timer netwatch6-live.service

systemctl list-timers 'netwatch6-*' --all --no-pager
journalctl -u netwatch6-collect.service -u netwatch6-live-export.service -n 40 --no-pager
date -u

sudo -u netwatch6_reader mariadb --protocol=SOCKET --user=netwatch6_reader netwatch6 \
  -e 'SELECT device_name, source_kind, captured_at_utc, health_status, cpu_percent, latency_ms
      FROM measurements ORDER BY captured_at_utc DESC LIMIT 10;'
~~~

Am besten verfolgt ihr für ein Gerät zwei Messungen mit verschiedenen `captured_at_utc`-Zeitstempeln. Nach dem nächsten JSON-Export und Browserabruf sollte die gewählte Kurve beide Zeitpunkte enthalten. Das Prüfergebnis ist besonders gut nachvollziehbar, wenn ihr SQL-Ausgabe, Browseransicht und verwendeten Commit zusammen festhaltet.

| Beobachtung | Sinnvolle Prüfung |
| --- | --- |
| Die Webseite öffnet sich nicht | IPv6-Verbindung zum DB-Pi, DNS-Namen oder direkten IPv6-Aufruf, Port 8086 und Webdienst prüfen. |
| Die Webseite öffnet sich, aber keine Geräte werden angezeigt | `live-status.json`, Export-Timer und letzte SQL-Messungen prüfen. |
| Nur ein Client fehlt | Eintrag, aktuelle Ethernet-IPv6-Adresse und Erreichbarkeit von `/metrics` vom DB-Pi aus prüfen. |
| Ein Gerät zeigt nur Antwortzeit | Messquelle prüfen. Bei `ICMPV6` sind CPU-, RAM- und Datenträgerwerte nicht vorhanden. |
| Geräte werden als veraltet angezeigt | Mess-, Import- und Exportzeitpunkte sowie UTC-Uhrzeit prüfen. |
| Im Diagramm steht zunächst ein einzelner Punkt | Auf einen weiteren Messzyklus warten. Der Browser zeichnet neue Messzeiten auf, sobald der Export sie enthält. |

## Entwicklung, Veröffentlichung und Stand

Die GitHub- und GitLab-Pipelines prüfen den versionierten Projektcode. Einzelheiten zu Build, Tests, Artefakten und dem simulierten Demo-Test stehen in der [CI/CD-Dokumentation](07_cicd_pipeline.md). Die neue Leistungsansicht wurde lokal im Browser mit einem Test-Datenfeed geprüft. Dabei wurden wiederholte Zeitstempel, ein gültiger Wert von `0 %`, fehlende Router-Metriken, der Gerätewechsel und die Zeitfenster kontrolliert.

Im Labor wurden der DB-Pi, Client 1 und der Router bereits mit echten Messungen und UTC-Zeitstempeln in der bisherigen Live-Ansicht geprüft. Die neue Leistungsansicht ist der vorbereitete Versionsstand im Repository. Ihre Auslieferung und ein erneuter End-to-End-Test mit den echten Labormesswerten erfolgen beim nächsten Zugriff auf den DB-Pi.
