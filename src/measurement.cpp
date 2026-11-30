#include <algorithm>
#include <cmath>
#include <ctime>
#include <initializer_list>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "netwatch6/csv.hpp"
#include "netwatch6/types.hpp"

namespace netwatch6 {

std::string toString(HealthStatus status) {
    switch (status) {
    case HealthStatus::Healthy:
        return "HEALTHY";
    case HealthStatus::Warning:
        return "WARNING";
    case HealthStatus::Critical:
        return "CRITICAL";
    case HealthStatus::Offline:
        return "OFFLINE";
    case HealthStatus::Unknown:
        return "UNKNOWN";
    }
    return "OFFLINE";
}

HealthStatus healthStatusFromString(const std::string& value) {
    const std::string normalized = lowercase(trim(value));
    if (normalized == "healthy") {
        return HealthStatus::Healthy;
    }
    if (normalized == "warning") {
        return HealthStatus::Warning;
    }
    if (normalized == "critical") {
        return HealthStatus::Critical;
    }
    if (normalized == "offline") {
        return HealthStatus::Offline;
    }
    if (normalized == "unknown") {
        return HealthStatus::Unknown;
    }
    throw std::runtime_error("Unbekannter Status: " + value);
}

std::string toString(ProbeError error) {
    switch (error) {
    case ProbeError::None:
        return "NONE";
    case ProbeError::Timeout:
        return "TIMEOUT";
    case ProbeError::Unreachable:
        return "UNREACHABLE";
    case ProbeError::ToolMissing:
        return "TOOL_MISSING";
    case ProbeError::InternalError:
        return "INTERNAL_ERROR";
    }
    return "INTERNAL_ERROR";
}

ProbeError probeErrorFromString(const std::string& value) {
    const std::string normalized = lowercase(trim(value));
    if (normalized == "none") {
        return ProbeError::None;
    }
    if (normalized == "timeout") {
        return ProbeError::Timeout;
    }
    if (normalized == "unreachable") {
        return ProbeError::Unreachable;
    }
    if (normalized == "tool_missing") {
        return ProbeError::ToolMissing;
    }
    if (normalized == "internal_error") {
        return ProbeError::InternalError;
    }
    throw std::runtime_error("Unbekannter Probe-Fehler: " + value);
}

HealthStatus evaluateHealth(const ProbeResult& probe, const std::optional<ServerMetrics>& metrics) {
    if (probe.error == ProbeError::ToolMissing || probe.error == ProbeError::InternalError) {
        return HealthStatus::Unknown;
    }
    if (!probe.reachable) {
        return HealthStatus::Offline;
    }

    const bool criticalLatency = probe.latencyMs && *probe.latencyMs >= 500.0;
    const bool warningLatency = probe.latencyMs && *probe.latencyMs >= 150.0;
    const bool criticalMetrics =
        metrics && (metrics->cpuPercent >= 95.0 || metrics->memoryPercent >= 95.0 ||
                    metrics->diskPercent >= 95.0);
    const bool warningMetrics =
        metrics && (metrics->cpuPercent >= 80.0 || metrics->memoryPercent >= 80.0 ||
                    metrics->diskPercent >= 80.0);

    if (criticalLatency || criticalMetrics) {
        return HealthStatus::Critical;
    }
    if (warningLatency || warningMetrics) {
        return HealthStatus::Warning;
    }
    return HealthStatus::Healthy;
}

void validateMeasurementValues(const Measurement& measurement) {
    if (measurement.probe.latencyMs &&
        (!std::isfinite(*measurement.probe.latencyMs) || *measurement.probe.latencyMs < 0.0)) {
        throw std::runtime_error("Latenz muss eine endliche, nichtnegative Zahl sein");
    }
    if (!measurement.metrics) {
        return;
    }
    for (const double value : {measurement.metrics->cpuPercent, measurement.metrics->memoryPercent,
                               measurement.metrics->diskPercent}) {
        if (!std::isfinite(value) || value < 0.0 || value > 100.0) {
            throw std::runtime_error(
                "Servermetrik muss eine endliche Zahl zwischen 0 und 100 sein");
        }
    }
}

std::string formatTimestamp(std::chrono::system_clock::time_point timestamp) {
    const std::time_t time = std::chrono::system_clock::to_time_t(timestamp);
    std::tm utc{};
#ifdef _WIN32
    gmtime_s(&utc, &time);
#else
    gmtime_r(&time, &utc);
#endif
    std::ostringstream stream;
    stream << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return stream.str();
}

std::chrono::system_clock::time_point parseTimestamp(const std::string& value) {
    std::tm utc{};
    std::istringstream stream(value);
    stream >> std::get_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    if (stream.fail()) {
        throw std::runtime_error("Ungueltiger UTC-Zeitstempel: " + value);
    }
    stream >> std::ws;
    if (stream.peek() != std::char_traits<char>::eof()) {
        throw std::runtime_error("Unerwarteter Text nach UTC-Zeitstempel: " + value);
    }
#ifdef _WIN32
    const std::time_t time = _mkgmtime(&utc);
#else
    const std::time_t time = timegm(&utc);
#endif
    if (time == static_cast<std::time_t>(-1)) {
        throw std::runtime_error("UTC-Zeitstempel liegt ausserhalb des gueltigen Bereichs: " +
                                 value);
    }
    const auto result = std::chrono::system_clock::from_time_t(time);
    if (formatTimestamp(result) != value) {
        throw std::runtime_error("Nicht existierender UTC-Zeitstempel: " + value);
    }
    return result;
}

} // namespace netwatch6
