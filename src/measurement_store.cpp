#include "netwatch6/measurement_store.hpp"

#include "netwatch6/csv.hpp"

#if NETWATCH6_HAS_SQLITE
#include "netwatch6/sqlite_measurement_store.hpp"
#endif

#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <mutex>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <unordered_map>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace netwatch6 {
namespace {

constexpr const char* csvHeader =
    "timestamp_utc,name,ipv6,location,role,status,reachable,latency_ms,"
    "probe_error,cpu_percent,memory_percent,disk_percent,detail";

class CsvFileLock {
  public:
    explicit CsvFileLock(const std::filesystem::path& dataPath) {
        std::filesystem::path lockPath = dataPath;
        lockPath += ".lock";
#ifdef _WIN32
        handle_ = CreateFileW(lockPath.c_str(), GENERIC_READ | GENERIC_WRITE,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
        if (handle_ == INVALID_HANDLE_VALUE) {
            throw std::runtime_error(
                "CSV-Sperrdatei kann nicht geoeffnet werden: " +
                std::error_code(static_cast<int>(GetLastError()), std::system_category())
                    .message());
        }
        if (!LockFileEx(handle_, LOCKFILE_EXCLUSIVE_LOCK, 0, MAXDWORD, MAXDWORD, &overlapped_)) {
            const DWORD error = GetLastError();
            CloseHandle(handle_);
            handle_ = INVALID_HANDLE_VALUE;
            throw std::runtime_error(
                "CSV-Sperre kann nicht gesetzt werden: " +
                std::error_code(static_cast<int>(error), std::system_category()).message());
        }
#else
        descriptor_ = open(lockPath.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, S_IRUSR | S_IWUSR);
        if (descriptor_ < 0) {
            throw std::runtime_error("CSV-Sperrdatei kann nicht geoeffnet werden: " +
                                     std::error_code(errno, std::generic_category()).message());
        }
        int result = 0;
        do {
            result = flock(descriptor_, LOCK_EX);
        } while (result != 0 && errno == EINTR);
        if (result != 0) {
            const int error = errno;
            close(descriptor_);
            descriptor_ = -1;
            throw std::runtime_error("CSV-Sperre kann nicht gesetzt werden: " +
                                     std::error_code(error, std::generic_category()).message());
        }
#endif
    }

    ~CsvFileLock() {
#ifdef _WIN32
        if (handle_ != INVALID_HANDLE_VALUE) {
            UnlockFileEx(handle_, 0, MAXDWORD, MAXDWORD, &overlapped_);
            CloseHandle(handle_);
        }
#else
        if (descriptor_ >= 0) {
            flock(descriptor_, LOCK_UN);
            close(descriptor_);
        }
#endif
    }

    CsvFileLock(const CsvFileLock&) = delete;
    CsvFileLock& operator=(const CsvFileLock&) = delete;

  private:
#ifdef _WIN32
    HANDLE handle_{INVALID_HANDLE_VALUE};
    OVERLAPPED overlapped_{};
#else
    int descriptor_{-1};
#endif
};

std::string formatOptional(const std::optional<double>& value) {
    if (!value) {
        return {};
    }
    if (!std::isfinite(*value)) {
        throw std::runtime_error("Nicht endlicher Messwert kann nicht gespeichert werden");
    }
    std::ostringstream stream;
    stream << std::setprecision(std::numeric_limits<double>::max_digits10) << *value;
    return stream.str();
}

std::string formatDouble(double value) {
    if (!std::isfinite(value)) {
        throw std::runtime_error("Nicht endlicher Messwert kann nicht gespeichert werden");
    }
    std::ostringstream stream;
    stream << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return stream.str();
}

std::optional<double> parseOptionalDouble(const std::string& value) {
    if (trim(value).empty()) {
        return std::nullopt;
    }
    std::size_t consumed = 0;
    const double parsed = std::stod(value, &consumed);
    if (consumed != value.size() || !std::isfinite(parsed)) {
        throw std::runtime_error("Ungueltige Gleitkommazahl in Messhistorie: " + value);
    }
    return parsed;
}

std::unordered_map<std::string, std::size_t> headerMap(const std::string& line) {
    const auto columns = parseCsvRow(line);
    std::unordered_map<std::string, std::size_t> result;
    for (std::size_t index = 0; index < columns.size(); ++index) {
        const std::string key = lowercase(trim(columns[index]));
        if (key.empty() || !result.emplace(key, index).second) {
            throw std::runtime_error("Leere oder doppelte Spalte in Messhistorie: " +
                                     columns[index]);
        }
    }
    return result;
}

std::string singleLine(std::string value) {
    for (char& character : value) {
        if (character == '\r' || character == '\n' || character == '\t') {
            character = ' ';
        }
    }
    return value;
}

std::string get(const std::vector<std::string>& row,
                const std::unordered_map<std::string, std::size_t>& header,
                const std::string& name) {
    const auto iterator = header.find(name);
    if (iterator == header.end() || iterator->second >= row.size()) {
        throw std::runtime_error("Messhistorie enthaelt nicht die Spalte '" + name + "'");
    }
    return row[iterator->second];
}

} // namespace

CsvMeasurementStore::CsvMeasurementStore(std::filesystem::path path) : path_(std::move(path)) {}

void CsvMeasurementStore::append(const std::vector<Measurement>& measurements) {
    if (measurements.empty()) {
        return;
    }

    std::ostringstream serialized;
    for (const auto& measurement : measurements) {
        validateMeasurementValues(measurement);
        const std::string cpu =
            measurement.metrics ? formatDouble(measurement.metrics->cpuPercent) : std::string{};
        const std::string memory =
            measurement.metrics ? formatDouble(measurement.metrics->memoryPercent) : std::string{};
        const std::string disk =
            measurement.metrics ? formatDouble(measurement.metrics->diskPercent) : std::string{};
        const std::vector<std::string> fields{formatTimestamp(measurement.timestamp),
                                              measurement.device.name,
                                              measurement.device.ipv6Address,
                                              measurement.device.location,
                                              measurement.device.role,
                                              toString(measurement.status),
                                              measurement.probe.reachable ? "true" : "false",
                                              formatOptional(measurement.probe.latencyMs),
                                              toString(measurement.probe.error),
                                              cpu,
                                              memory,
                                              disk,
                                              singleLine(measurement.probe.detail)};
        for (std::size_t index = 0; index < fields.size(); ++index) {
            if (index > 0) {
                serialized << ',';
            }
            serialized << encodeCsvField(fields[index]);
        }
        serialized << '\n';
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (!path_.parent_path().empty()) {
        std::filesystem::create_directories(path_.parent_path());
    }
    CsvFileLock fileLock(path_);

    const bool writeHeader =
        !std::filesystem::exists(path_) || std::filesystem::file_size(path_) == 0;
    if (!writeHeader) {
        std::ifstream existing(path_, std::ios::binary);
        std::string existingHeader;
        if (!existing || !std::getline(existing, existingHeader)) {
            throw std::runtime_error("Schema der Messhistorie kann nicht gelesen werden: " +
                                     path_.string());
        }
        if (!existingHeader.empty() && existingHeader.back() == '\r') {
            existingHeader.pop_back();
        }
        if (existingHeader != csvHeader) {
            throw std::runtime_error(
                "Messhistorie hat ein inkompatibles Schema und wird nicht erweitert: " +
                path_.string());
        }
        existing.clear();
        existing.seekg(0, std::ios::end);
        const std::streamoff length = existing.tellg();
        if (length <= 0) {
            throw std::runtime_error("Messhistorie hat ein unlesbares Dateiende: " +
                                     path_.string());
        }
        existing.seekg(-1, std::ios::end);
        char last = '\0';
        existing.get(last);
        if (!existing || last != '\n') {
            throw std::runtime_error("Messhistorie endet mit einem unvollstaendigen Datensatz und "
                                     "wird nicht erweitert: " +
                                     path_.string());
        }
    }
    std::ofstream output(path_, std::ios::app);
    if (!output) {
        throw std::runtime_error("Messhistorie kann nicht geschrieben werden: " + path_.string());
    }
    if (writeHeader) {
        output << csvHeader << '\n';
    }
    output << serialized.str();
    output.flush();
    if (!output) {
        throw std::runtime_error("Messhistorie wurde nicht vollstaendig geschrieben: " +
                                 path_.string());
    }
    output.close();
    if (output.fail()) {
        throw std::runtime_error("Messhistorie konnte nicht geschlossen werden: " + path_.string());
    }
}

std::vector<Measurement> CsvMeasurementStore::readAll() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!std::filesystem::exists(path_)) {
        return {};
    }
    CsvFileLock fileLock(path_);
    std::ifstream input(path_);
    if (!input) {
        throw std::runtime_error("Messhistorie kann nicht gelesen werden: " + path_.string());
    }

    std::string line;
    if (!std::getline(input, line)) {
        return {};
    }
    const auto header = headerMap(line);
    std::vector<Measurement> measurements;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty()) {
            continue;
        }
        try {
            const auto row = parseCsvRow(line);
            Measurement measurement;
            measurement.timestamp = parseTimestamp(get(row, header, "timestamp_utc"));
            measurement.device.name = get(row, header, "name");
            measurement.device.ipv6Address = get(row, header, "ipv6");
            measurement.device.location = get(row, header, "location");
            measurement.device.role = get(row, header, "role");
            measurement.device.enabled = true;
            measurement.status = healthStatusFromString(get(row, header, "status"));
            measurement.probe.reachable = parseBoolean(get(row, header, "reachable"));
            measurement.probe.latencyMs = parseOptionalDouble(get(row, header, "latency_ms"));
            measurement.probe.error = probeErrorFromString(get(row, header, "probe_error"));
            measurement.probe.detail = get(row, header, "detail");

            const auto cpu = parseOptionalDouble(get(row, header, "cpu_percent"));
            const auto memory = parseOptionalDouble(get(row, header, "memory_percent"));
            const auto disk = parseOptionalDouble(get(row, header, "disk_percent"));
            const unsigned int metricFields = static_cast<unsigned int>(cpu.has_value()) +
                                              static_cast<unsigned int>(memory.has_value()) +
                                              static_cast<unsigned int>(disk.has_value());
            if (metricFields != 0 && metricFields != 3) {
                throw std::runtime_error(
                    "CPU-, RAM- und Disk-Metrik muessen gemeinsam vorhanden sein");
            }
            if (cpu && memory && disk) {
                measurement.metrics = ServerMetrics{*cpu, *memory, *disk};
            }
            validateMeasurementValues(measurement);
            measurements.push_back(std::move(measurement));
        } catch (const std::exception& exception) {
            throw std::runtime_error("Fehler in Messhistorie, Zeile " + std::to_string(lineNumber) +
                                     ": " + exception.what());
        }
    }
    return measurements;
}

AvailabilityByDevice CsvMeasurementStore::readAvailability() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!std::filesystem::exists(path_)) {
        return {};
    }
    CsvFileLock fileLock(path_);
    std::ifstream input(path_);
    if (!input) {
        throw std::runtime_error("Messhistorie kann nicht gelesen werden: " + path_.string());
    }
    std::string line;
    if (!std::getline(input, line)) {
        return {};
    }
    const auto header = headerMap(line);
    AvailabilityByDevice availability;
    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (trim(line).empty()) {
            continue;
        }
        try {
            const auto row = parseCsvRow(line);
            const std::string name = get(row, header, "name");
            const HealthStatus status = healthStatusFromString(get(row, header, "status"));
            if (status == HealthStatus::Unknown) {
                continue;
            }
            auto& summary = availability[name];
            ++summary.known;
            if (status != HealthStatus::Offline) {
                ++summary.reachable;
            }
        } catch (const std::exception& exception) {
            throw std::runtime_error("Fehler in Messhistorie, Zeile " + std::to_string(lineNumber) +
                                     ": " + exception.what());
        }
    }
    return availability;
}

std::unique_ptr<IMeasurementStore> makeMeasurementStore(StorageBackend backend,
                                                        const std::filesystem::path& path) {
    if (backend == StorageBackend::Csv) {
        return std::make_unique<CsvMeasurementStore>(path);
    }
#if NETWATCH6_HAS_SQLITE
    return std::make_unique<SqliteMeasurementStore>(path);
#else
    throw std::runtime_error(
        "SQLite wurde beim Build nicht gefunden. CSV verwenden oder mit SQLite3 neu bauen.");
#endif
}

bool sqliteSupportAvailable() {
#if NETWATCH6_HAS_SQLITE
    return true;
#else
    return false;
#endif
}

} // namespace netwatch6
