#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>

namespace netwatch6 {

struct Device {
    std::string name;
    std::string ipv6Address;
    std::string location;
    std::string role;
    bool enabled{true};
};

struct ServerMetrics {
    double cpuPercent{0.0};
    double memoryPercent{0.0};
    double diskPercent{0.0};
};

enum class ProbeError { None, Timeout, Unreachable, ToolMissing, InternalError };

struct ProbeResult {
    bool reachable{false};
    std::optional<double> latencyMs;
    ProbeError error{ProbeError::None};
    std::string detail;
};

enum class HealthStatus { Healthy, Warning, Critical, Offline, Unknown };

struct Measurement {
    std::chrono::system_clock::time_point timestamp;
    Device device;
    ProbeResult probe;
    std::optional<ServerMetrics> metrics;
    HealthStatus status{HealthStatus::Offline};
};

struct AvailabilitySummary {
    std::size_t reachable{0};
    std::size_t known{0};
};

using AvailabilityByDevice = std::unordered_map<std::string, AvailabilitySummary>;

std::string toString(HealthStatus status);
HealthStatus healthStatusFromString(const std::string& value);
std::string toString(ProbeError error);
ProbeError probeErrorFromString(const std::string& value);
HealthStatus evaluateHealth(const ProbeResult& probe, const std::optional<ServerMetrics>& metrics);
void validateMeasurementValues(const Measurement& measurement);
std::string formatTimestamp(std::chrono::system_clock::time_point timestamp);
std::chrono::system_clock::time_point parseTimestamp(const std::string& value);

} // namespace netwatch6
