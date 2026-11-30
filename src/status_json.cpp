#include "netwatch6/status_json.hpp"

#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string_view>

#include "netwatch6/output_file.hpp"

namespace netwatch6 {
namespace {

void writeString(std::ostream& out, std::string_view text) {
    constexpr char hex[] = "0123456789abcdef";
    out << '"';
    for (const char character : text) {
        const auto byte = static_cast<unsigned char>(character);
        if (character == '"' || character == '\\') {
            out << '\\' << character;
        } else if (byte < 0x20) {
            out << "\\u00" << hex[byte >> 4] << hex[byte & 0x0f];
        } else {
            out << character;
        }
    }
    out << '"';
}

void writeMeasurement(std::ostream& out, const Measurement& measurement) {
    validateMeasurementValues(measurement);
    out << "{\"name\":";
    writeString(out, measurement.device.name);
    out << ",\"ipv6\":";
    writeString(out, measurement.device.ipv6Address);
    out << ",\"location\":";
    writeString(out, measurement.device.location);
    out << ",\"role\":";
    writeString(out, measurement.device.role);
    out << ",\"status\":";
    writeString(out, toString(measurement.status));
    out << ",\"probe_error\":";
    writeString(out, toString(measurement.probe.error));
    out << ",\"reachable\":" << measurement.probe.reachable << ",\"latency_ms\":";
    if (measurement.probe.latencyMs) {
        out << *measurement.probe.latencyMs;
    } else {
        out << "null";
    }
    out << ",\"metrics\":";
    if (measurement.metrics) {
        const auto& metrics = *measurement.metrics;
        out << "{\"cpu_percent\":" << metrics.cpuPercent
            << ",\"memory_percent\":" << metrics.memoryPercent
            << ",\"disk_percent\":" << metrics.diskPercent << '}';
    } else {
        out << "null";
    }
    out << '}';
}

} // namespace

void writeStatusJson(const std::filesystem::path& path,
                     const std::vector<Measurement>& measurements, bool simulated) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::boolalpha << std::setprecision(std::numeric_limits<double>::max_digits10);
    out << "{\n  \"schema_version\":1,\n  \"collected_at\":";
    if (measurements.empty()) {
        out << "null";
    } else {
        writeString(out, formatTimestamp(measurements.front().timestamp));
    }
    out << ",\n  \"simulated\":" << simulated << ",\n  \"devices\":[";
    for (std::size_t index = 0; index < measurements.size(); ++index) {
        if (index != 0) {
            out << ',';
        }
        out << "\n    ";
        writeMeasurement(out, measurements[index]);
    }
    out << "\n  ]\n}\n";
    writeOutputFile(path, out.str());
}

} // namespace netwatch6
