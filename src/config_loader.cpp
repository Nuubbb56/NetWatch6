#include "netwatch6/config_loader.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

#include "netwatch6/csv.hpp"
#include "netwatch6/ipv6.hpp"

namespace netwatch6 {
namespace {

std::unordered_map<std::string, std::size_t> readHeader(const std::string& line) {
    const auto columns = parseCsvRow(line);
    std::unordered_map<std::string, std::size_t> result;
    for (std::size_t index = 0; index < columns.size(); ++index) {
        const std::string key = lowercase(trim(columns[index]));
        if (key.empty() || !result.emplace(key, index).second) {
            throw std::runtime_error("Leere oder doppelte CSV-Spalte: " + columns[index]);
        }
    }
    return result;
}

std::string field(const std::vector<std::string>& row,
                  const std::unordered_map<std::string, std::size_t>& header,
                  const std::string& name, std::size_t lineNumber, bool required = true) {
    const auto iterator = header.find(name);
    if (iterator == header.end()) {
        if (required) {
            throw std::runtime_error("Erforderliche CSV-Spalte fehlt: " + name);
        }
        return {};
    }
    if (iterator->second >= row.size()) {
        if (required) {
            throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) +
                                     " enthaelt kein Feld '" + name + "'");
        }
        return {};
    }
    return trim(row[iterator->second]);
}

double percentage(const std::string& value, const std::string& column, std::size_t lineNumber) {
    std::size_t consumed = 0;
    double result = 0.0;
    try {
        result = std::stod(value, &consumed);
    } catch (const std::exception&) {
        throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) + ": '" + column +
                                 "' ist keine Zahl");
    }
    if (consumed != value.size() || !std::isfinite(result) || result < 0.0 || result > 100.0) {
        throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) + ": '" + column +
                                 "' muss zwischen 0 und 100 liegen");
    }
    return result;
}

bool ignorable(const std::string& line) {
    const std::string cleaned = trim(line);
    return cleaned.empty() || cleaned.front() == '#';
}

} // namespace

std::vector<Device> ConfigLoader::loadDevices(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Geraetedatei kann nicht geoeffnet werden: " + path.string());
    }

    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!ignorable(line)) {
            break;
        }
    }
    if (ignorable(line)) {
        throw std::runtime_error("Geraetedatei ist leer: " + path.string());
    }

    const auto header = readHeader(line);
    for (const auto* required : {"name", "ipv6", "location", "role", "enabled"}) {
        if (header.find(required) == header.end()) {
            throw std::runtime_error(std::string("Erforderliche CSV-Spalte fehlt: ") + required);
        }
    }

    std::vector<Device> devices;
    std::unordered_set<std::string> names;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (ignorable(line)) {
            continue;
        }

        const auto row = parseCsvRow(line);
        Device device;
        device.name = field(row, header, "name", lineNumber);
        device.ipv6Address = field(row, header, "ipv6", lineNumber);
        device.location = field(row, header, "location", lineNumber);
        device.role = field(row, header, "role", lineNumber);
        device.enabled = parseBoolean(field(row, header, "enabled", lineNumber));

        if (device.name.empty()) {
            throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) +
                                     ": Geraetename darf nicht leer sein");
        }
        if (!names.insert(lowercase(device.name)).second) {
            throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) +
                                     ": doppelter Geraetename '" + device.name + "'");
        }
        if (!isValidIpv6Address(device.ipv6Address)) {
            throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) +
                                     ": ungueltige IPv6-Adresse '" + device.ipv6Address + "'");
        }
        devices.push_back(std::move(device));
    }

    if (devices.empty()) {
        throw std::runtime_error("Geraetedatei enthaelt keine Geraete: " + path.string());
    }
    return devices;
}

std::unordered_map<std::string, ServerMetrics>
ConfigLoader::loadServerMetrics(const std::filesystem::path& path, bool missingFileIsAllowed) {
    std::ifstream input(path);
    if (!input) {
        if (missingFileIsAllowed && !std::filesystem::exists(path)) {
            return {};
        }
        throw std::runtime_error("Metrikdatei kann nicht geoeffnet werden: " + path.string());
    }

    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (!ignorable(line)) {
            break;
        }
    }
    if (ignorable(line)) {
        return {};
    }

    const auto header = readHeader(line);
    for (const auto* required : {"device", "cpu_percent", "memory_percent", "disk_percent"}) {
        if (header.find(required) == header.end()) {
            throw std::runtime_error(std::string("Erforderliche CSV-Spalte fehlt: ") + required);
        }
    }

    std::unordered_map<std::string, ServerMetrics> metrics;
    std::unordered_set<std::string> names;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (ignorable(line)) {
            continue;
        }
        const auto row = parseCsvRow(line);
        const std::string deviceName = field(row, header, "device", lineNumber);
        if (deviceName.empty()) {
            throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) +
                                     ": Geraetename darf nicht leer sein");
        }
        const std::string key = lowercase(deviceName);
        if (!names.insert(key).second) {
            throw std::runtime_error("CSV-Zeile " + std::to_string(lineNumber) +
                                     ": doppelte Metriken fuer '" + deviceName + "'");
        }
        ServerMetrics values;
        values.cpuPercent =
            percentage(field(row, header, "cpu_percent", lineNumber), "cpu_percent", lineNumber);
        values.memoryPercent = percentage(field(row, header, "memory_percent", lineNumber),
                                          "memory_percent", lineNumber);
        values.diskPercent =
            percentage(field(row, header, "disk_percent", lineNumber), "disk_percent", lineNumber);
        metrics[key] = values;
    }
    return metrics;
}

} // namespace netwatch6
