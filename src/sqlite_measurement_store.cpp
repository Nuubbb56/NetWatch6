#include "netwatch6/sqlite_measurement_store.hpp"

#include <stdexcept>
#include <string>

#include <sqlite3.h>

namespace netwatch6 {
namespace {

void check(int result, sqlite3* database, const char* operation) {
    if (result != SQLITE_OK && result != SQLITE_DONE && result != SQLITE_ROW) {
        throw std::runtime_error(std::string(operation) + ": " + sqlite3_errmsg(database));
    }
}

void execute(sqlite3* database, const char* sql) {
    char* message = nullptr;
    const int result = sqlite3_exec(database, sql, nullptr, nullptr, &message);
    if (result != SQLITE_OK) {
        const std::string detail = message ? message : sqlite3_errmsg(database);
        sqlite3_free(message);
        throw std::runtime_error("SQLite-Anweisung fehlgeschlagen: " + detail);
    }
}

void bindText(sqlite3_stmt* statement, int index, const std::string& value) {
    const int result = sqlite3_bind_text(statement, index, value.c_str(),
                                         static_cast<int>(value.size()), SQLITE_TRANSIENT);
    if (result != SQLITE_OK) {
        throw std::runtime_error("SQLite-Textparameter konnte nicht gebunden werden");
    }
}

std::string columnText(sqlite3_stmt* statement, int index) {
    const auto* text = sqlite3_column_text(statement, index);
    return text ? reinterpret_cast<const char*>(text) : std::string{};
}

} // namespace

struct SqliteMeasurementStore::Impl {
    sqlite3* database{nullptr};

    ~Impl() {
        if (database) {
            sqlite3_close(database);
        }
    }
};

SqliteMeasurementStore::SqliteMeasurementStore(std::filesystem::path path)
    : impl_(std::make_unique<Impl>()) {
    if (!path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path());
    }
#ifdef _WIN32
    const int result = sqlite3_open16(path.c_str(), &impl_->database);
#else
    const int result = sqlite3_open(path.string().c_str(), &impl_->database);
#endif
    if (result != SQLITE_OK) {
        const std::string detail =
            impl_->database ? sqlite3_errmsg(impl_->database) : "unbekannter Fehler";
        if (impl_->database) {
            sqlite3_close(impl_->database);
            impl_->database = nullptr;
        }
        throw std::runtime_error("SQLite-Datenbank kann nicht geoeffnet werden: " + detail);
    }

    execute(impl_->database, "PRAGMA foreign_keys = ON;");
    check(sqlite3_busy_timeout(impl_->database, 5000), impl_->database,
          "SQLite-Busy-Timeout setzen");
    execute(impl_->database, "PRAGMA journal_mode = WAL;");
    execute(impl_->database, "CREATE TABLE IF NOT EXISTS measurements ("
                             "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                             "timestamp_utc TEXT NOT NULL,"
                             "name TEXT NOT NULL,"
                             "ipv6 TEXT NOT NULL,"
                             "location TEXT NOT NULL,"
                             "role TEXT NOT NULL,"
                             "status TEXT NOT NULL CHECK(status IN "
                             "('HEALTHY','WARNING','CRITICAL','OFFLINE','UNKNOWN')),"
                             "reachable INTEGER NOT NULL CHECK(reachable IN (0,1)),"
                             "latency_ms REAL CHECK(latency_ms IS NULL OR latency_ms >= 0),"
                             "probe_error TEXT NOT NULL CHECK(probe_error IN "
                             "('NONE','TIMEOUT','UNREACHABLE','TOOL_MISSING','INTERNAL_ERROR')),"
                             "cpu_percent REAL,"
                             "memory_percent REAL,"
                             "disk_percent REAL,"
                             "detail TEXT NOT NULL,"
                             "CHECK((cpu_percent IS NULL AND memory_percent IS NULL AND "
                             "disk_percent IS NULL) OR (cpu_percent BETWEEN 0 AND 100 AND "
                             "memory_percent BETWEEN 0 AND 100 AND disk_percent BETWEEN 0 AND 100))"
                             ");");
    execute(impl_->database, "CREATE INDEX IF NOT EXISTS idx_measurements_device_time "
                             "ON measurements(name, timestamp_utc);");
}

SqliteMeasurementStore::~SqliteMeasurementStore() = default;

void SqliteMeasurementStore::append(const std::vector<Measurement>& measurements) {
    if (measurements.empty()) {
        return;
    }
    for (const auto& measurement : measurements) {
        validateMeasurementValues(measurement);
    }
    static const char* sql = "INSERT INTO measurements("
                             "timestamp_utc,name,ipv6,location,role,status,reachable,latency_ms,"
                             "probe_error,cpu_percent,memory_percent,disk_percent,detail"
                             ") VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?);";

    execute(impl_->database, "BEGIN IMMEDIATE TRANSACTION;");
    sqlite3_stmt* statement = nullptr;
    try {
        check(sqlite3_prepare_v2(impl_->database, sql, -1, &statement, nullptr), impl_->database,
              "SQLite-Insert vorbereiten");
        for (const auto& measurement : measurements) {
            check(sqlite3_reset(statement), impl_->database, "SQLite-Insert zuruecksetzen");
            check(sqlite3_clear_bindings(statement), impl_->database, "SQLite-Parameter leeren");
            bindText(statement, 1, formatTimestamp(measurement.timestamp));
            bindText(statement, 2, measurement.device.name);
            bindText(statement, 3, measurement.device.ipv6Address);
            bindText(statement, 4, measurement.device.location);
            bindText(statement, 5, measurement.device.role);
            bindText(statement, 6, toString(measurement.status));
            check(sqlite3_bind_int(statement, 7, measurement.probe.reachable ? 1 : 0),
                  impl_->database, "SQLite-Reachable binden");
            if (measurement.probe.latencyMs) {
                check(sqlite3_bind_double(statement, 8, *measurement.probe.latencyMs),
                      impl_->database, "SQLite-Latenz binden");
            } else {
                check(sqlite3_bind_null(statement, 8), impl_->database,
                      "SQLite-Latenz-NULL binden");
            }
            bindText(statement, 9, toString(measurement.probe.error));
            if (measurement.metrics) {
                check(sqlite3_bind_double(statement, 10, measurement.metrics->cpuPercent),
                      impl_->database, "SQLite-CPU binden");
                check(sqlite3_bind_double(statement, 11, measurement.metrics->memoryPercent),
                      impl_->database, "SQLite-RAM binden");
                check(sqlite3_bind_double(statement, 12, measurement.metrics->diskPercent),
                      impl_->database, "SQLite-Disk binden");
            } else {
                check(sqlite3_bind_null(statement, 10), impl_->database, "SQLite-CPU-NULL binden");
                check(sqlite3_bind_null(statement, 11), impl_->database, "SQLite-RAM-NULL binden");
                check(sqlite3_bind_null(statement, 12), impl_->database, "SQLite-Disk-NULL binden");
            }
            bindText(statement, 13, measurement.probe.detail);
            check(sqlite3_step(statement), impl_->database, "SQLite-Messung speichern");
        }
        sqlite3_finalize(statement);
        statement = nullptr;
        execute(impl_->database, "COMMIT;");
    } catch (...) {
        if (statement) {
            sqlite3_finalize(statement);
        }
        sqlite3_exec(impl_->database, "ROLLBACK;", nullptr, nullptr, nullptr);
        throw;
    }
}

std::vector<Measurement> SqliteMeasurementStore::readAll() const {
    static const char* sql =
        "SELECT timestamp_utc,name,ipv6,location,role,status,reachable,latency_ms,"
        "probe_error,cpu_percent,memory_percent,disk_percent,detail "
        "FROM measurements ORDER BY id;";
    sqlite3_stmt* statement = nullptr;
    check(sqlite3_prepare_v2(impl_->database, sql, -1, &statement, nullptr), impl_->database,
          "SQLite-Select vorbereiten");

    std::vector<Measurement> measurements;
    try {
        int result = SQLITE_OK;
        while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
            Measurement measurement;
            measurement.timestamp = parseTimestamp(columnText(statement, 0));
            measurement.device = Device{columnText(statement, 1), columnText(statement, 2),
                                        columnText(statement, 3), columnText(statement, 4), true};
            measurement.status = healthStatusFromString(columnText(statement, 5));
            measurement.probe.reachable = sqlite3_column_int(statement, 6) != 0;
            if (sqlite3_column_type(statement, 7) != SQLITE_NULL) {
                measurement.probe.latencyMs = sqlite3_column_double(statement, 7);
            }
            measurement.probe.error = probeErrorFromString(columnText(statement, 8));
            const bool cpuPresent = sqlite3_column_type(statement, 9) != SQLITE_NULL;
            const bool memoryPresent = sqlite3_column_type(statement, 10) != SQLITE_NULL;
            const bool diskPresent = sqlite3_column_type(statement, 11) != SQLITE_NULL;
            const unsigned int metricFields = static_cast<unsigned int>(cpuPresent) +
                                              static_cast<unsigned int>(memoryPresent) +
                                              static_cast<unsigned int>(diskPresent);
            if (metricFields != 0 && metricFields != 3) {
                throw std::runtime_error(
                    "SQLite-Messung enthaelt nur einen Teil der Servermetriken");
            }
            if (cpuPresent && memoryPresent && diskPresent) {
                measurement.metrics = ServerMetrics{sqlite3_column_double(statement, 9),
                                                    sqlite3_column_double(statement, 10),
                                                    sqlite3_column_double(statement, 11)};
            }
            measurement.probe.detail = columnText(statement, 12);
            validateMeasurementValues(measurement);
            measurements.push_back(std::move(measurement));
        }
        check(result, impl_->database, "SQLite-Messungen lesen");
        sqlite3_finalize(statement);
    } catch (...) {
        sqlite3_finalize(statement);
        throw;
    }
    return measurements;
}

AvailabilityByDevice SqliteMeasurementStore::readAvailability() const {
    static const char* sql =
        "SELECT name,"
        "SUM(CASE WHEN status <> 'OFFLINE' AND status <> 'UNKNOWN' THEN 1 ELSE 0 END),"
        "SUM(CASE WHEN status <> 'UNKNOWN' THEN 1 ELSE 0 END) "
        "FROM measurements GROUP BY name;";
    sqlite3_stmt* statement = nullptr;
    check(sqlite3_prepare_v2(impl_->database, sql, -1, &statement, nullptr), impl_->database,
          "SQLite-Verfuegbarkeit vorbereiten");
    AvailabilityByDevice availability;
    try {
        int result = SQLITE_OK;
        while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
            AvailabilitySummary summary;
            summary.reachable = static_cast<std::size_t>(sqlite3_column_int64(statement, 1));
            summary.known = static_cast<std::size_t>(sqlite3_column_int64(statement, 2));
            availability[columnText(statement, 0)] = summary;
        }
        check(result, impl_->database, "SQLite-Verfuegbarkeit lesen");
        sqlite3_finalize(statement);
    } catch (...) {
        sqlite3_finalize(statement);
        throw;
    }
    return availability;
}

} // namespace netwatch6
