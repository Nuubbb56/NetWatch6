# NetWatch6 mit Raspberry Pis, Servern und MariaDB

## Datenweg im Labornetz

Ein zentraler Linux-Server betreibt NetWatch6 und MariaDB. Auf den überwachten Raspberry
Pis und Linux-Servern läuft Prometheus Node Exporter. NetWatch6 ruft nur die Geräte aus
seiner IPv6-Geräteliste ab. Ein Prometheus-Server ist dafür nicht erforderlich.

```text
Raspberry Pis und Linux-Server
    │ Node Exporter /metrics, HTTP über IPv6, TCP 9100
    ▼
NetWatch6 (C++): Messwerte berechnen, Fehler bewerten und CSV schreiben
    │ lokale Mess-CSV pro Quelle
    ▼
netwatch6-mariadb (C++): CSV lesen und vorbereitete INSERTs ausführen
    │ lokaler MariaDB-Unix-Socket
    ▼
MariaDB netwatch6.measurements → SQL-Abfragen und Auswertung
```

Beschränkt den Zugang zu Port 9100 auf den Monitorserver im Labornetz. Die Pis brauchen
keine Datenbankanmeldung. Die Datenbank ist über ihren Unix-Socket erreichbar. Für diesen
Aufbau kann der MariaDB-Netzwerkport 3306 im Labornetz geschlossen bleiben.

## Form der Messdaten

Eine Zeile entspricht einer Messung für ein Gerät in einem Zyklus. Sie enthält den
Kollektor, die Quelle, den UTC-Zeitstempel sowie Name, IPv6-Adresse, Standort und Rolle.
Dazu kommen Zustand, Erreichbarkeit, Dauer in Millisekunden und Fehlerursache. Für Node
Exporter ist die Dauer die HTTP-Antwortzeit. Für ICMPv6 ist sie die Ping-Latenz.

| Feldgruppe | Typ in MariaDB | Beispiel |
| --- | --- | --- |
| Messzeit | DATETIME in UTC mit Sekundenauflösung | 2026-12-07 09:00:30 |
| Quelle | ENUM | NODE_EXPORTER für das Labornetz |
| Kennzeichnung | VARCHAR | lab-server, Raspi-01, Labor, Sensor |
| IPv6-Adresse | VARCHAR | fd42:6e65:7477:1::10 oder fe80::10%eth0 |
| Ergebnis | ENUM, TINYINT, DOUBLE | HEALTHY, 1, 8.4 ms |
| CPU, RAM und Root-Dateisystem | DOUBLE oder NULL | 21.3 %, 42.8 %, 64.0 % |
| Fehler | ENUM und TEXT | TIMEOUT mit Detail zum fehlgeschlagenen Abruf |

NULL bedeutet, dass ein Messwert fehlt. 0 bedeutet, dass der Wert tatsächlich null war.
IP-Adressen werden als Text übernommen, damit bei Link-Local-Adressen die
Schnittstellenkennung aus der Geräteliste erhalten bleibt. Der Primärschlüssel besteht
aus Kollektor-ID, Quelle, Gerätename und Messzeit. Je Gerät, Kollektor und Quelle kann
eine Messung pro Sekunde gespeichert werden. Verwendet daher je Kollektor eine eigene,
stabile ID und benennt die Geräte innerhalb eines Kollektors eindeutig.

Die Quellen NODE_EXPORTER, ICMPV6 und SIMULATION bleiben in getrennten Dateien und werden
beim Import ausdrücklich angegeben. Das CSV-Format selbst enthält keine Quellenkennung.

## Installation auf dem Linux-Monitorserver

Vorausgesetzt sind ein freigegebener Linux-Server oder Raspberry Pi, MariaDB mit
Unix-Socket-Authentifizierung und ein C++17-Compiler. Unter Debian Bookworm oder neueren
kompatiblen Systemen:

```sh
sudo apt install mariadb-server mariadb-client libmariadb-dev \
  pkg-config build-essential cmake libcurl4-openssl-dev
cmake -S . -B build/lab -DNETWATCH6_WITH_PI=ON -DNETWATCH6_WITH_MARIADB=ON
cmake --build build/lab --parallel
sudo cmake --install build/lab --prefix /opt/netwatch6
```

DB-Schema und Linux-Dienstkonten einrichten. Die Systemkonten werden einmalig angelegt.
Die SQL-Dateien sind wiederholt ausführbar, solange das vorhandene Schema derselben
Version entspricht. Bestehende Datensätze bleiben erhalten.

```sh
sudo useradd --system --user-group --no-create-home --shell /usr/sbin/nologin netwatch6_writer
sudo useradd --system --user-group --no-create-home --shell /usr/sbin/nologin netwatch6_reader
sudo mariadb < sql/mariadb/01_schema.sql
sudo mariadb < sql/mariadb/02_benutzer_linux.sql
```

MariaDB prüft am lokalen Socket die Linux-Benutzeridentität. netwatch6_writer hat
INSERT-Rechte für die Messtabelle. netwatch6_reader hat SELECT-Rechte. Die benötigten
Zugänge erfordern keine Passwörter im Projekt. Falls MariaDB einen abweichenden
Socketpfad verwendet, unterstützt der Importer NETWATCH6_MARIADB_SOCKET.

## Erster Laborlauf

Installiert Node Exporter auf den vorgesehenen Geräten. Kopiert die Gerätevorlage auf
den Monitorserver und tragt die tatsächlichen IPv6-Adressen ein. Aktiviert nur die
freigegebenen Geräte, die der Monitorserver erreichen soll.

```sh
sudo install -d -m 0750 -o netwatch6_writer -g netwatch6_writer /var/lib/netwatch6
sudo install -m 0640 -o root -g netwatch6_writer \
  config/pi_devices.example.csv /var/lib/netwatch6/pi_devices.csv
sudoedit /var/lib/netwatch6/pi_devices.csv

sudo -u netwatch6_writer /opt/netwatch6/bin/netwatch6 --pi \
  --devices /var/lib/netwatch6/pi_devices.csv --once --timeout-ms 4000 \
  --csv /var/lib/netwatch6/pi-measurements.csv \
  --dashboard /var/lib/netwatch6/pi.html \
  --status-json /var/lib/netwatch6/pi-status.json \
  --log /var/lib/netwatch6/pi-monitor.log

sudo -u netwatch6_writer /opt/netwatch6/bin/netwatch6-mariadb \
  /var/lib/netwatch6/pi-measurements.csv lab-server NODE_EXPORTER

sudo -u netwatch6_reader mariadb --protocol=SOCKET -u netwatch6_reader \
  < sql/mariadb/03_abfragen.sql
```

Der Importer gibt die Anzahl gelesener, neuer und bereits vorhandener Zeilen aus.
Ein zweiter Import derselben Datei mit derselben Kollektor-ID und Quelle soll null
neue Zeilen schreiben. Bereits vorhandene Zeilen bleiben in ihrer ursprünglichen Form
erhalten. Weitere Datenbankfehler führen zum Abbruch und zum Rollback des Imports.
Die CSV bleibt als Puffer erhalten und kann nach Wiederherstellung der Verbindung
erneut eingelesen werden.

## Wiederkehrender Betrieb

Für den Dauerbetrieb kann der Monitor mit --interval 30 statt --once im Hintergrund als
Linux-Dienst laufen. Der Import wird davon unabhängig beispielsweise alle fünf Minuten
gestartet. Folgende Zeile ist für die Crontab von netwatch6_writer vorgesehen:

```cron
*/5 * * * * /usr/bin/flock -n /var/lib/netwatch6/mariadb-sync.lock /opt/netwatch6/bin/netwatch6-mariadb /var/lib/netwatch6/pi-measurements.csv lab-server NODE_EXPORTER >>/var/lib/netwatch6/mariadb-sync.log 2>&1
```

Bei jedem Import liest der Prototyp die zugehörige CSV vollständig ein. Haltet die aktive
Datei deshalb für den Dauerbetrieb klein, etwa durch tageweise Archivierung nach einem
erfolgreichen Import. Beendet den Monitor vor einem manuellen Wechsel der aktiven CSV.
Die MariaDB-Auswertungen sind unabhängig von der CSV-Datei.

### Automatische Messung auf dem MariaDB-Pi

Der systemd-Timer aus `deploy/netwatch6-collect` startet ungefähr alle 30 Sekunden
einen Messlauf. Der C++-Monitor erfasst die Servermetriken über Node Exporter.
Mit optionaler Routeradresse prüft er zusätzlich Erreichbarkeit und Ping-Latenz
über ICMPv6. Der Importer speichert jede Messung in `netwatch6.measurements` mit
dem ursprünglichen UTC-Messzeitpunkt in `captured_at_utc`. Das Dashboard zeigt
je Gerät und Messquelle den neuesten Eintrag, der Verlauf bleibt in MariaDB.

Nach dem C++-Build müssen beide Programme sowie eine passende ARM64-Version von
Node Exporter unter `/opt/netwatch6/bin` liegen. Der Installer erwartet für
Node Exporter den Dateinamen `prometheus-node-exporter` und startet den Dienst
an der IPv6-Adresse des MariaDB-Pis. Für eine lokale Messung bleibt TCP-Port 9100
in der Firewall für andere Rechner geschlossen.

~~~sh
sudo sh deploy/netwatch6-collect/install.sh fd00::10 server-pi fd00::1 labor-router
systemctl status netwatch6-node-exporter.service netwatch6-collect.timer
~~~

Ersetzt die Beispieladressen und Gerätenamen durch die Werte eures Labors.
Die letzten beiden Argumente könnt ihr bei einer Erstinstallation ohne Router
weglassen. Die Gerätelisten liegen danach unter `/etc/netwatch6-collect`.
Bei einem Importfehler verbleiben die Messdateien bis zum nächsten Importversuch
im Verzeichnis `/var/lib/netwatch6-collect/pending`.

## Live-Dashboard auf einem Client-Pi

Der Client-Pi öffnet das Dashboard im Browser. Auf dem MariaDB-Pi liest der
systemd-Dienst die neuesten Messwerte je Gerät, Kollektor und Quelle mit dem
Lesekonto netwatch6_reader über den lokalen Unix-Socket. Die Abfrage berücksichtigt
`NODE_EXPORTER` und `ICMPV6`. Der Export schreibt ungefähr alle zehn Sekunden
eine JSON-Datei. Der HTTP-Dienst stellt die Seite und den letzten Export über die
angegebene IPv6-Adresse auf Port 8086 bereit. Der Browser fragt den Stand alle
zehn Sekunden ab und kennzeichnet veraltete Messwerte und Verbindungsfehler.

Installiert das Dashboard auf dem MariaDB-Pi nach dem Einrichten des Schemas und
der Konten. Vorausgesetzt sind systemd, der MariaDB-Client und BusyBox mit dem
Applet `httpd`. Ersetzt die Beispieladresse durch die konfigurierte IPv6-Adresse
des MariaDB-Pis.

~~~sh
sudo sh deploy/netwatch6-live/install.sh fd00::10
systemctl status netwatch6-live.service netwatch6-live-export.timer
~~~

Auf dem Client-Pi öffnet ihr `http://[fd00::10]:8086/` mit der tatsächlichen
Serveradresse. Der Pi braucht eine IPv6-Verbindung zum Server und einen Browser.
Der HTTP-Dienst liefert interne Geräte- und Messdaten an Clients, die diesen Port
im Labornetz erreichen. Gebt TCP-Port 8086 bei aktiver Firewall gezielt für
das IPv6-Client-Netz frei. Der Client braucht kein MariaDB-Konto.

Die Aktualität der Messwerte hängt davon ab, wie oft der C++-Monitor misst
und der C++-Importer neue Zeilen in MariaDB schreibt. Startet den Import zeitnah
nach der Messung, wenn neue Werte im Dashboard kurzfristig erscheinen sollen.
Ein leerer Gerätestand bedeutet, dass MariaDB noch keine echten Messreihen enthält.

Bedienung, Diagrammfunktionen und die Prüfung auf dem DB-Pi beschreibt die [Betriebsdokumentation](12_betrieb_und_leistungsansicht.md).

## SQL-Dateien

| Datei | Verwendung |
| --- | --- |
| 01_schema.sql | Datenbank, Messtabelle, Primärschlüssel, Zeitindex und Wertebereiche anlegen |
| 02_benutzer_linux.sql | Schreib- und Lesekonten für den lokalen Linux-Socket einrichten |
| 03_abfragen.sql | Letzte echte Messwerte, Verfügbarkeit und Störungen auswerten |
| 04_live_status.sql | Neueste echte Messwerte als JSON für das Live-Dashboard ausgeben |

Grundlagen für den Import sind der [MariaDB Connector/C](https://mariadb.com/docs/connectors/mariadb-connector-c)
und die [Unix-Socket-Authentifizierung](https://mariadb.com/docs/server/reference/plugins/authentication-plugins/authentication-plugin-unix-socket).

## Prüfstand vom 07.12.2026

MariaDB 10.11.16 hat das Schema zweimal verarbeitet. Mit Beispieldaten wurden der
vorbereitete INSERT aus dem C++-Importer, NULL-Werte, IPv6 mit Schnittstellenkennung,
doppelte Schlüssel, Prozentgrenzen, die drei Auswertungsabfragen sowie die getrennten
INSERT- und SELECT-Rechte geprüft. Die isolierte Testinstanz lief unter Windows lokal
über eine Named Pipe. Die C++17-Syntaxprüfung mit Connector/C-Headern und der
Standardbuild mit deaktiviertem MariaDB-Importer waren erfolgreich.

Der vollständige Import mit der Unix-Socket-Anmeldung und die Messungen von euren
echten Geräten werden im Linux-Labor abgenommen.
