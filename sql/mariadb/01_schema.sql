-- Als MariaDB-Administrator ausführen.
CREATE DATABASE IF NOT EXISTS netwatch6
    CHARACTER SET utf8mb4 COLLATE utf8mb4_bin;

USE netwatch6;

CREATE TABLE IF NOT EXISTS measurements (
    collector_id    VARCHAR(64) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    source_kind     ENUM('NODE_EXPORTER', 'ICMPV6', 'SIMULATION') NOT NULL,
    captured_at_utc DATETIME NOT NULL,
    device_name     VARCHAR(160) NOT NULL,
    ipv6_address    VARCHAR(128) CHARACTER SET ascii COLLATE ascii_bin NOT NULL,
    location        VARCHAR(160) NOT NULL,
    device_role     VARCHAR(160) NOT NULL,
    health_status   ENUM('HEALTHY', 'WARNING', 'CRITICAL', 'OFFLINE', 'UNKNOWN') NOT NULL,
    reachable       TINYINT UNSIGNED NOT NULL,
    latency_ms      DOUBLE NULL,
    probe_error     ENUM('NONE', 'TIMEOUT', 'UNREACHABLE', 'TOOL_MISSING', 'INTERNAL_ERROR') NOT NULL,
    cpu_percent     DOUBLE NULL,
    memory_percent  DOUBLE NULL,
    disk_percent    DOUBLE NULL,
    detail          TEXT NOT NULL,

    PRIMARY KEY (collector_id, source_kind, device_name, captured_at_utc),
    INDEX ix_measurements_time (captured_at_utc),

    CONSTRAINT ck_measurement_reachable CHECK (reachable IN (0, 1)),
    CONSTRAINT ck_measurement_latency CHECK (latency_ms IS NULL OR latency_ms >= 0),
    CONSTRAINT ck_measurement_cpu CHECK (cpu_percent IS NULL OR cpu_percent BETWEEN 0 AND 100),
    CONSTRAINT ck_measurement_memory CHECK (memory_percent IS NULL OR memory_percent BETWEEN 0 AND 100),
    CONSTRAINT ck_measurement_disk CHECK (disk_percent IS NULL OR disk_percent BETWEEN 0 AND 100),
    CONSTRAINT ck_measurement_metrics CHECK (
        (cpu_percent IS NULL AND memory_percent IS NULL AND disk_percent IS NULL)
        OR (cpu_percent IS NOT NULL AND memory_percent IS NOT NULL AND disk_percent IS NOT NULL)
    )
) ENGINE = InnoDB DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_bin;
