#include "netwatch6/pi_metrics.hpp"

#include <cmath>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace netwatch6 {
namespace {

using Labels = std::map<std::string, std::string>;
using CpuKey = std::pair<std::string, std::string>;

struct Sample {
    Labels labels;
    double value;
};

struct Snapshot {
    std::map<CpuKey, double> cpu;
    std::optional<double> bootTime;
    std::optional<double> memoryTotal;
    std::optional<double> memoryAvailable;
    std::optional<Sample> diskSize;
    std::optional<Sample> diskAvailable;
};

void expect(std::istream& input, char character) {
    input >> std::ws;
    if (input.get() != character) {
        throw std::runtime_error("Ungueltige Node-Exporter-Labels");
    }
}

Labels readLabels(std::istream& input) {
    Labels labels;
    expect(input, '{');
    input >> std::ws;
    while (input.peek() != '}') {
        std::string name;
        while (input.peek() != '=' && input.peek() != std::char_traits<char>::eof()) {
            const auto next = static_cast<char>(input.peek());
            if ((next < 'a' || next > 'z') && (next < 'A' || next > 'Z') &&
                (next < '0' || next > '9') && next != '_') {
                break;
            }
            name.push_back(static_cast<char>(input.get()));
        }
        if (name.empty()) {
            throw std::runtime_error("Ungueltiger Node-Exporter-Labelname");
        }
        expect(input, '=');
        expect(input, '"');
        std::string value;
        for (int next = input.get(); next != '"'; next = input.get()) {
            if (next == std::char_traits<char>::eof()) {
                throw std::runtime_error("Abgeschnittener Node-Exporter-Labelwert");
            }
            if (next == '\\') {
                next = input.get();
                if (next == 'n') {
                    next = '\n';
                } else if (next != '"' && next != '\\') {
                    throw std::runtime_error("Ungueltiger Node-Exporter-Labelwert");
                }
            }
            value.push_back(static_cast<char>(next));
        }
        if (!labels.emplace(std::move(name), std::move(value)).second) {
            throw std::runtime_error("Doppeltes Node-Exporter-Label");
        }
        input >> std::ws;
        if (input.peek() == '}') {
            break;
        }
        expect(input, ',');
        input >> std::ws;
    }
    expect(input, '}');
    return labels;
}

Sample readSample(std::string_view text) {
    std::istringstream input{std::string(text)};
    input.imbue(std::locale::classic());
    Labels labels;
    if (input.peek() == '{') {
        labels = readLabels(input);
    }
    double value = 0;
    if (!(input >> value) || !std::isfinite(value) || value < 0) {
        throw std::runtime_error("Ungueltiger Node-Exporter-Messwert");
    }
    return {std::move(labels), value};
}

template <typename Value> void assignOnce(std::optional<Value>& destination, Value value) {
    if (destination) {
        throw std::runtime_error("Doppelter Node-Exporter-Messwert");
    }
    destination = std::move(value);
}

Snapshot readSnapshot(std::string_view text) {
    Snapshot result;
    while (!text.empty()) {
        const auto end = text.find('\n');
        const auto line = text.substr(0, end);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
        const auto metricEnd = line.find_first_of("{ \t\r");
        const auto name = line.substr(0, metricEnd);
        if (metricEnd == std::string_view::npos || name.empty() || name.front() == '#') {
            continue;
        }
        const auto sample = [&] { return readSample(line.substr(metricEnd)); };
        if (name == "node_cpu_seconds_total") {
            auto point = sample();
            if (!result.cpu
                     .emplace(CpuKey{point.labels.at("cpu"), point.labels.at("mode")}, point.value)
                     .second) {
                throw std::runtime_error("Doppelter CPU-Zaehler");
            }
        } else if (name == "node_boot_time_seconds") {
            assignOnce(result.bootTime, sample().value);
        } else if (name == "node_memory_MemTotal_bytes") {
            assignOnce(result.memoryTotal, sample().value);
        } else if (name == "node_memory_MemAvailable_bytes") {
            assignOnce(result.memoryAvailable, sample().value);
        } else if (name == "node_filesystem_size_bytes" || name == "node_filesystem_avail_bytes") {
            auto point = sample();
            const auto mount = point.labels.find("mountpoint");
            if (mount != point.labels.end() && mount->second == "/") {
                auto& output =
                    name == "node_filesystem_size_bytes" ? result.diskSize : result.diskAvailable;
                assignOnce(output, std::move(point));
            }
        }
    }
    return result;
}

double usagePercent(double total, double free) {
    if (total <= 0 || free < 0 || free > total || !std::isfinite(total)) {
        throw std::runtime_error("Node-Exporter-Messwerte sind inkonsistent");
    }
    return (1.0 - free / total) * 100.0;
}

double cpuPercent(const Snapshot& first, const Snapshot& second) {
    if (!first.bootTime || first.bootTime != second.bootTime ||
        first.cpu.size() != second.cpu.size()) {
        throw std::runtime_error("CPU-Zaehler nicht vergleichbar, z.B. nach einem Neustart");
    }
    double total = 0;
    double idle = 0;
    bool hasIdle = false;
    for (const auto& entry : second.cpu) {
        const auto older = first.cpu.find(entry.first);
        if (older == first.cpu.end() || entry.second < older->second) {
            throw std::runtime_error("CPU-Zaehler nicht vergleichbar");
        }
        const double delta = entry.second - older->second;
        total += delta;
        if (entry.first.second == "idle") {
            hasIdle = true;
            idle += delta;
        }
    }
    if (!hasIdle) {
        throw std::runtime_error("CPU-Leerlaufzaehler fehlt");
    }
    return usagePercent(total, idle);
}

} // namespace

ServerMetrics calculatePiMetrics(std::string_view first, std::string_view second) {
    const auto previous = readSnapshot(first);
    const auto current = readSnapshot(second);
    if (!current.memoryTotal || !current.memoryAvailable || !current.diskSize ||
        !current.diskAvailable || current.diskSize->labels != current.diskAvailable->labels) {
        throw std::runtime_error("Node Exporter liefert keine vollstaendigen RAM-/Root-Metriken");
    }
    return {cpuPercent(previous, current),
            usagePercent(*current.memoryTotal, *current.memoryAvailable),
            usagePercent(current.diskSize->value, current.diskAvailable->value)};
}

} // namespace netwatch6
