-- Eine JSON-Zeile mit der letzten echten Messung je Kollektor, Quelle und Gerät.
SET SESSION group_concat_max_len = 4194304;

WITH latest AS (
    SELECT collector_id, source_kind, device_name, MAX(captured_at_utc) AS captured_at_utc
    FROM measurements
    WHERE source_kind IN ('NODE_EXPORTER', 'ICMPV6')
    GROUP BY collector_id, source_kind, device_name
)
SELECT JSON_OBJECT(
    'schema_version', 1,
    'exported_at', DATE_FORMAT(UTC_TIMESTAMP(), '%Y-%m-%dT%H:%i:%sZ'),
    'devices', JSON_QUERY(COALESCE(JSON_ARRAYAGG(
        JSON_OBJECT(
            'name', m.device_name,
            'collector', m.collector_id,
            'source', m.source_kind,
            'ipv6', m.ipv6_address,
            'location', m.location,
            'role', m.device_role,
            'captured_at', DATE_FORMAT(m.captured_at_utc, '%Y-%m-%dT%H:%i:%sZ'),
            'status', m.health_status,
            'latency_ms', m.latency_ms,
            'cpu_percent', m.cpu_percent,
            'memory_percent', m.memory_percent,
            'disk_percent', m.disk_percent,
            'probe_error', m.probe_error,
            'detail', LEFT(m.detail, 400)
        ) ORDER BY m.collector_id, m.device_name, m.source_kind
    ), '[]'), '$')
)
FROM latest
JOIN measurements AS m USING (collector_id, source_kind, device_name, captured_at_utc);
