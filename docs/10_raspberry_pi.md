# NetWatch6 mit Raspberry Pis

Ein zentraler Rechner im Labor fragt die eingetragenen Raspberry Pis über IPv6 ab. Auf jedem Ziel läuft Prometheus Node Exporter. NetWatch6 verwendet dessen HTTP-Endpunkt und benötigt dafür keinen Prometheus-Server. Der zentrale Rechner kann selbst ein Raspberry Pi sein. [Node-Exporter-Dokumentation](https://prometheus.io/docs/guides/node-exporter/)

## 1. Zielgeräte vorbereiten

Das Beispiel ist für ein freigegebenes Labor mit Raspberry Pi OS auf Debian-Basis gedacht. Für den HTTP-Endpunkt ist Port 9100 vorgesehen. Beschränke den Zugriff vor der Inbetriebnahme auf den Monitorrechner im Labor, etwa mit der vorhandenen Firewall. Der Pi-Modus verwendet direktes HTTP ohne Anmeldung und ist für dieses isolierte Netz vorgesehen.

Auf jedem freigegebenen Pi mit vorhandener Paketquelle:

```sh
sudo apt install prometheus-node-exporter
systemctl status prometheus-node-exporter
ip -6 addr show
```

Den Exporter gibt es in Debian für ARM64 und ARMHF. Verwende eine vom Monitorrechner erreichbare IPv6-Adresse des Pi. Bei Link-Local-Adressen die Schnittstelle des Monitorrechners angeben, beispielsweise `fe80::a%eth0`. [Debian-Paket für Node Exporter](https://packages.debian.org/en/trixie/net/prometheus-node-exporter)

## 2. Monitor bauen

Auf einem freigegebenen Linux-Rechner mit C++17-Compiler, CMake ab 3.20 und libcurl ab 7.85. Für Debian Bookworm oder Trixie können die Entwicklungswerkzeuge aus der Paketverwaltung installiert werden:

```sh
sudo apt install build-essential cmake libcurl4-openssl-dev
cmake -S . -B build/pi -DNETWATCH6_WITH_PI=ON
cmake --build build/pi --target netwatch6
./build/pi/netwatch6 --version
```

Die Versionsausgabe muss `Raspberry Pi: ja` anzeigen. Die Windows-EXE im Abgabepaket stammt aus dem bisherigen Standardbuild. Für den Pi-Modus ist der neue Build oben vorgesehen. Die Mindestversion von libcurl ergibt sich aus der Einschränkung der erlaubten URL-Protokolle. [libcurl-Referenz](https://curl.se/libcurl/c/CURLOPT_PROTOCOLS_STR.html)

## 3. Geräteliste eintragen und starten

Kopiere `config/pi_devices.example.csv` nach `config/pi_devices.csv`. Die Vorlage enthält zwei deaktivierte Beispielgeräte. Trage eure tatsächlichen Adressen ein und setze `enabled` für die vorgesehenen Geräte auf `true`. Gib beim Aufruf genau diese Liste an.

```sh
./build/pi/netwatch6 --pi --devices config/pi_devices.csv --once --timeout-ms 4000
```

Mit `--interval 30` statt `--once` folgen weitere Zyklen mit 30 Sekunden Pause. Mit `--pi-port N` kann ein gemeinsam verwendeter anderer Exporter-Port angegeben werden. Der Modus misst jeweils die konfigurierten Ziele. Die vorhandene CSV mit fiktiven Servermetriken wird im Pi-Modus nicht eingelesen.

| Datei | Inhalt |
|---|---|
| `dashboard/pi.html` | Gerätestatus, letzte HTTP-Antwortzeit, CPU, RAM, Root-Dateisystem und historische Verfügbarkeit |
| `data/pi-measurements.csv` | Messverlauf |
| `data/pi-status.json` | Letzter vollständiger Zyklus mit `simulated: false` |
| `logs/netwatch6-pi.log` | Programmablauf |

## Messverlauf zentral speichern

Die Datei `data/pi-measurements.csv` kann der optionale C++-Importer in MariaDB übernehmen. Auf dem Monitorserver laufen dazu die Datenerfassung und die Datenbank. Die Exporter können auf Raspberry Pis und weiteren Linux-Servern laufen. Einrichtung und SQL-Dateien stehen in der [MariaDB-Anleitung](11_mariadb_netzwerkspeicherung.md).

## Messwerte und Fehler

Pro Pi erfolgen zwei Anfragen mit etwa einer Sekunde Abstand, damit die CPU-Auslastung aus den Änderungen der Zähler berechnet werden kann. RAM nutzt den verfügbaren Speicher. Datenträger nutzt den für normale Benutzer verfügbaren Platz auf `/`. Angezeigt wird die Dauer der zweiten HTTP-Abfrage. Für die Auswertung gelten die vorhandenen NetWatch6-Schwellenwerte.

`OFFLINE` bedeutet im Pi-Modus, dass der Exporter nicht rechtzeitig erreichbar war. `UNKNOWN` steht für Fehler wie unvollständige Werte, eine unerwartete HTTP-Antwort oder CPU-Zähler nach einem Neustart. In diesen Fällen bleiben ausgefallene Werte leer. Das Verhalten eines Pi außerhalb des Exporters wird damit nicht beurteilt.

## Prüfstand

MSVC hat die geänderten Quellen für den Standardbuild und den Pi-Build mit C++17 und `/W4 /WX /Zs` ohne Fehler geprüft. Für den Pi-Build wurden die offiziellen libcurl-Header verwendet. Der Build auf Raspberry Pi OS und ein Live-Lauf gegen Raspberry Pis stehen für die Laborabnahme aus.
