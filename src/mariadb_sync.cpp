#include <array>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

#include <mysql.h>
#include <mysqld_error.h>

#include "netwatch6/measurement_store.hpp"

namespace {

using Connection = std::unique_ptr<MYSQL, decltype(&mysql_close)>;
using Statement = std::unique_ptr<MYSQL_STMT, decltype(&mysql_stmt_close)>;

void setOption(MYSQL* connection, mysql_option option, const void* value) {
    if (mysql_options(connection, option, value) != 0) {
        throw std::runtime_error(std::string("MariaDB-Clientoption konnte nicht gesetzt werden: ") +
                                 mysql_error(connection));
    }
}

Connection connect() {
    Connection connection(mysql_init(nullptr), mysql_close);
    if (!connection) {
        throw std::runtime_error("MariaDB-Client konnte nicht initialisiert werden");
    }

    const unsigned int protocol = MYSQL_PROTOCOL_SOCKET;
    const unsigned int timeoutSeconds = 5;
    setOption(connection.get(), MYSQL_OPT_PROTOCOL, &protocol);
    setOption(connection.get(), MYSQL_OPT_CONNECT_TIMEOUT, &timeoutSeconds);
    setOption(connection.get(), MYSQL_OPT_READ_TIMEOUT, &timeoutSeconds);
    setOption(connection.get(), MYSQL_OPT_WRITE_TIMEOUT, &timeoutSeconds);
    setOption(connection.get(), MYSQL_SET_CHARSET_NAME, "utf8mb4");

    const char* socket = std::getenv("NETWATCH6_MARIADB_SOCKET");
    if (socket && !*socket) {
        socket = nullptr;
    }
    if (!mysql_real_connect(connection.get(), "localhost", "netwatch6_writer", nullptr, "netwatch6",
                            0, socket, 0)) {
        throw std::runtime_error(std::string("MariaDB-Socket-Verbindung fehlgeschlagen: ") +
                                 mysql_error(connection.get()));
    }
    if (mysql_query(connection.get(),
                    "SET SESSION sql_mode = CONCAT_WS(',', NULLIF(@@SESSION.sql_mode, ''), "
                    "'STRICT_ALL_TABLES')") != 0) {
        throw std::runtime_error(std::string("MariaDB-Sitzung konnte nicht konfiguriert werden: ") +
                                 mysql_error(connection.get()));
    }
    return connection;
}

MYSQL_BIND textParameter(const std::string& value) {
    MYSQL_BIND result{};
    result.buffer_type = MYSQL_TYPE_STRING;
    result.buffer = const_cast<char*>(value.data());
    result.buffer_length = static_cast<unsigned long>(value.size());
    return result;
}

MYSQL_BIND numberParameter(const double* value) {
    MYSQL_BIND result{};
    result.buffer_type = value ? MYSQL_TYPE_DOUBLE : MYSQL_TYPE_NULL;
    result.buffer = const_cast<double*>(value);
    return result;
}

bool insertMeasurement(MYSQL_STMT* statement, const std::string& collector,
                       const std::string& source, const netwatch6::Measurement& measurement) {
    auto timestamp = netwatch6::formatTimestamp(measurement.timestamp);
    timestamp[10] = ' ';
    timestamp.pop_back();
    const auto status = netwatch6::toString(measurement.status);
    const auto error = netwatch6::toString(measurement.probe.error);
    unsigned char reachable = measurement.probe.reachable ? 1 : 0;
    MYSQL_BIND reachableParameter{};
    reachableParameter.buffer_type = MYSQL_TYPE_TINY;
    reachableParameter.buffer = &reachable;
    reachableParameter.is_unsigned = 1;

    const auto& metrics = measurement.metrics;
    std::array<MYSQL_BIND, 15> parameters{
        textParameter(collector),
        textParameter(source),
        textParameter(timestamp),
        textParameter(measurement.device.name),
        textParameter(measurement.device.ipv6Address),
        textParameter(measurement.device.location),
        textParameter(measurement.device.role),
        textParameter(status),
        reachableParameter,
        numberParameter(measurement.probe.latencyMs ? &*measurement.probe.latencyMs : nullptr),
        textParameter(error),
        numberParameter(metrics ? &metrics->cpuPercent : nullptr),
        numberParameter(metrics ? &metrics->memoryPercent : nullptr),
        numberParameter(metrics ? &metrics->diskPercent : nullptr),
        textParameter(measurement.probe.detail),
    };
    if (mysql_stmt_bind_param(statement, parameters.data()) != 0) {
        throw std::runtime_error(std::string("MariaDB-Parameter konnten nicht gebunden werden: ") +
                                 mysql_stmt_error(statement));
    }
    if (mysql_stmt_execute(statement) == 0) {
        return true;
    }
    if (mysql_stmt_errno(statement) == ER_DUP_ENTRY) {
        return false;
    }
    throw std::runtime_error(std::string("Messung konnte nicht gespeichert werden: ") +
                             mysql_stmt_error(statement));
}

std::size_t saveMeasurements(const std::vector<netwatch6::Measurement>& measurements,
                             const std::string& collector, const std::string& source) {
    if (measurements.empty()) {
        return 0;
    }
    auto connection = connect();
    Statement statement(mysql_stmt_init(connection.get()), mysql_stmt_close);
    if (!statement) {
        throw std::runtime_error("MariaDB-Anweisung konnte nicht initialisiert werden");
    }
    constexpr char insert[] =
        "INSERT INTO measurements "
        "(collector_id, source_kind, captured_at_utc, device_name, ipv6_address, location, "
        "device_role, health_status, reachable, latency_ms, probe_error, cpu_percent, "
        "memory_percent, disk_percent, detail) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, "
        "?)";
    if (mysql_stmt_prepare(statement.get(), insert, sizeof(insert) - 1) != 0) {
        throw std::runtime_error(std::string("MariaDB-INSERT konnte nicht vorbereitet werden: ") +
                                 mysql_stmt_error(statement.get()));
    }
    if (mysql_autocommit(connection.get(), 0) != 0) {
        throw std::runtime_error(
            std::string("MariaDB-Transaktion konnte nicht gestartet werden: ") +
            mysql_error(connection.get()));
    }

    std::size_t inserted = 0;
    try {
        for (const auto& measurement : measurements) {
            if (insertMeasurement(statement.get(), collector, source, measurement)) {
                ++inserted;
            }
        }
        if (mysql_commit(connection.get()) != 0) {
            throw std::runtime_error(std::string("MariaDB-Commit fehlgeschlagen: ") +
                                     mysql_error(connection.get()));
        }
    } catch (...) {
        mysql_rollback(connection.get());
        throw;
    }
    return inserted;
}

void printUsage(std::ostream& output) {
    output << "Aufruf: netwatch6-mariadb CSV KOLLEKTOR-ID QUELLE\n"
           << "QUELLE: NODE_EXPORTER, ICMPV6 oder SIMULATION\n"
           << "Import als Linux-Benutzer netwatch6_writer ueber den lokalen MariaDB-Socket.\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        printUsage(std::cout);
        return 0;
    }
    if (argc != 4) {
        printUsage(std::cerr);
        return 2;
    }
    try {
        const std::filesystem::path csv(argv[1]);
        const std::string collector(argv[2]);
        const std::string source(argv[3]);
        if (collector.empty() || collector.size() > 64 ||
            collector.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                        "0123456789-_.") != std::string::npos) {
            throw std::invalid_argument("Kollektor-ID muss 1 bis 64 Zeichen aus A-Z, a-z, "
                                        "0-9, Punkt, Bindestrich oder Unterstrich enthalten");
        }
        if (source != "NODE_EXPORTER" && source != "ICMPV6" && source != "SIMULATION") {
            throw std::invalid_argument("Quelle muss NODE_EXPORTER, ICMPV6 oder SIMULATION sein");
        }
        if (!std::filesystem::is_regular_file(csv)) {
            throw std::invalid_argument("Mess-CSV fehlt oder ist keine regulaere Datei");
        }

        const auto measurements = netwatch6::CsvMeasurementStore(csv).readAll();
        const auto inserted = saveMeasurements(measurements, collector, source);
        std::cout << "Messungen gelesen: " << measurements.size() << ", gespeichert: " << inserted
                  << ", bereits vorhanden: " << measurements.size() - inserted << '\n';
        return 0;
    } catch (const std::exception& exception) {
        std::cerr << "MariaDB-Import fehlgeschlagen: " << exception.what()
                  << "\nDie CSV kann erneut importiert werden.\n";
        return 1;
    }
}
