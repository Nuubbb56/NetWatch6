-- Als MariaDB-Administrator auf dem Linux-Monitorserver ausführen.
-- Die gleichnamigen Linux-Benutzer authentifizieren sich über den Unix-Socket.
CREATE USER IF NOT EXISTS 'netwatch6_writer'@'localhost' IDENTIFIED VIA unix_socket;
CREATE USER IF NOT EXISTS 'netwatch6_reader'@'localhost' IDENTIFIED VIA unix_socket;

GRANT INSERT ON netwatch6.measurements TO 'netwatch6_writer'@'localhost';
GRANT SELECT ON netwatch6.measurements TO 'netwatch6_reader'@'localhost';
