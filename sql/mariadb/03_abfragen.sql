USE netwatch6;

-- Letzte Messung jedes Geräts im echten Node-Exporter-Betrieb.
WITH ranked AS (
    SELECT captured_at_utc, collector_id, device_name, ipv6_address, location,
           health_status, latency_ms, cpu_percent, memory_percent, disk_percent,
           ROW_NUMBER() OVER (
               PARTITION BY collector_id, device_name
               ORDER BY captured_at_utc DESC
           ) AS position
    FROM measurements
    WHERE source_kind = 'NODE_EXPORTER'
)
SELECT captured_at_utc, collector_id, device_name, ipv6_address, location,
       health_status, latency_ms, cpu_percent, memory_percent, disk_percent
FROM ranked
WHERE position = 1
ORDER BY collector_id, device_name;

-- Verfügbarkeit bezogen auf Messzyklen der letzten 24 Stunden.
-- UNKNOWN wird getrennt gezählt und bleibt aus dem Nenner.
SELECT collector_id, device_name, COUNT(*) AS cycles,
       SUM(CASE WHEN health_status = 'UNKNOWN' THEN 1 ELSE 0 END) AS unknown_cycles,
       ROUND(
           100.0 * SUM(CASE WHEN health_status IN ('HEALTHY', 'WARNING', 'CRITICAL') THEN 1 ELSE 0 END)
           / NULLIF(SUM(CASE WHEN health_status <> 'UNKNOWN' THEN 1 ELSE 0 END), 0),
           2
       ) AS availability_percent
FROM measurements
WHERE source_kind = 'NODE_EXPORTER'
  AND captured_at_utc >= UTC_TIMESTAMP() - INTERVAL 1 DAY
GROUP BY collector_id, device_name
ORDER BY collector_id, device_name;

-- Störungen mit Zeitstempel und Fehlerursache.
SELECT captured_at_utc, collector_id, device_name, ipv6_address, health_status, probe_error, detail
FROM measurements
WHERE source_kind = 'NODE_EXPORTER'
  AND health_status IN ('OFFLINE', 'UNKNOWN', 'CRITICAL')
  AND captured_at_utc >= UTC_TIMESTAMP() - INTERVAL 7 DAY
ORDER BY captured_at_utc DESC
LIMIT 100;
