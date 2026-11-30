#include "netwatch6/dashboard.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>

#include "netwatch6/output_file.hpp"

namespace netwatch6 {
namespace {

std::string htmlEscape(const std::string& value) {
    std::string result;
    result.reserve(value.size());
    for (const char character : value) {
        switch (character) {
        case '&':
            result += "&amp;";
            break;
        case '<':
            result += "&lt;";
            break;
        case '>':
            result += "&gt;";
            break;
        case '"':
            result += "&quot;";
            break;
        case '\'':
            result += "&#39;";
            break;
        default:
            result.push_back(character);
        }
    }
    return result;
}

std::string formatNumber(const std::optional<double>& value, const char* suffix = "") {
    if (!value) {
        return "–";
    }
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << *value << suffix;
    return stream.str();
}

std::string formatMetric(const std::optional<ServerMetrics>& metrics,
                         double ServerMetrics::* member) {
    if (!metrics) {
        return "–";
    }
    return formatNumber((*metrics).*member, " %");
}

std::string statusClass(HealthStatus status) {
    switch (status) {
    case HealthStatus::Healthy:
        return "healthy";
    case HealthStatus::Warning:
        return "warning";
    case HealthStatus::Critical:
        return "critical";
    case HealthStatus::Offline:
        return "offline";
    case HealthStatus::Unknown:
        return "unknown";
    }
    return "unknown";
}

std::string statusLabel(HealthStatus status) {
    switch (status) {
    case HealthStatus::Healthy:
        return "Online";
    case HealthStatus::Warning:
        return "Warnung";
    case HealthStatus::Critical:
        return "Kritisch";
    case HealthStatus::Offline:
        return "Offline";
    case HealthStatus::Unknown:
        return "Unbekannt";
    }
    return "Unbekannt";
}

int severity(HealthStatus status) {
    switch (status) {
    case HealthStatus::Offline:
        return 0;
    case HealthStatus::Critical:
        return 1;
    case HealthStatus::Warning:
        return 2;
    case HealthStatus::Unknown:
        return 3;
    case HealthStatus::Healthy:
        return 4;
    }
    return 5;
}

std::string availabilityText(const AvailabilitySummary& availability) {
    if (availability.known == 0) {
        return "–";
    }
    const double percent = 100.0 * static_cast<double>(availability.reachable) /
                           static_cast<double>(availability.known);
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(1) << percent << " %";
    return stream.str();
}

} // namespace

void DashboardGenerator::write(const std::filesystem::path& outputPath,
                               const std::vector<Measurement>& latest,
                               const AvailabilityByDevice& availability) {
    std::vector<Measurement> sorted = latest;
    std::sort(sorted.begin(), sorted.end(), [](const Measurement& left, const Measurement& right) {
        const int leftSeverity = severity(left.status);
        const int rightSeverity = severity(right.status);
        return leftSeverity != rightSeverity ? leftSeverity < rightSeverity
                                             : left.device.name < right.device.name;
    });

    std::map<HealthStatus, std::size_t> counts;
    double latencyTotal = 0.0;
    std::size_t latencyCount = 0;
    for (const auto& measurement : latest) {
        ++counts[measurement.status];
        if (measurement.probe.latencyMs) {
            latencyTotal += *measurement.probe.latencyMs;
            ++latencyCount;
        }
    }

    std::ostringstream html;
    html << "<!doctype html>\n<html lang=\"de\"><head><meta charset=\"utf-8\">\n"
         << "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n"
         << "<meta http-equiv=\"refresh\" content=\"30\">\n"
         << "<title>NetWatch6 – IPv6-Monitoring</title>\n<style>\n"
         << ":root{color-scheme:dark;--bg:#08111f;--panel:#111f33;--line:#263952;"
            "--text:#edf4ff;--muted:#9eb0c8;--accent:#54c7ec}"
         << "*{box-sizing:border-box}body{margin:0;background:linear-gradient(145deg,#07101d,#"
            "0e2133);"
            "color:var(--text);font:15px/1.5 system-ui,Segoe UI,sans-serif}"
         << "main{max-width:1280px;margin:auto;padding:32px 20px 56px}"
         << "h1{margin:0;font-size:clamp(28px,4vw,48px);letter-spacing:-.04em}"
         << ".subtitle{color:var(--muted);margin:6px 0 28px}.cards{display:grid;"
            "grid-template-columns:repeat(auto-fit,minmax(155px,1fr));gap:12px;margin-bottom:22px}"
         << ".card,.table-wrap{background:rgba(17,31,51,.9);border:1px solid var(--line);"
            "border-radius:16px;box-shadow:0 18px 45px #0004}.card{padding:18px}"
         << ".card span{display:block;color:var(--muted);font-size:12px;text-transform:uppercase;"
            "letter-spacing:.09em}.card strong{font-size:30px}"
         << ".table-wrap{overflow:auto}table{border-collapse:collapse;width:100%;min-width:1050px}"
         << "th,td{text-align:left;padding:14px 13px;border-bottom:1px solid var(--line);"
            "vertical-align:top}th{color:var(--muted);font-size:11px;text-transform:uppercase;"
            "letter-spacing:.08em}tr:last-child td{border-bottom:0}"
         << ".badge{display:inline-flex;align-items:center;gap:7px;border-radius:999px;padding:5px "
            "10px;"
            "font-weight:700;font-size:12px}.badge:before{content:'';width:8px;height:8px;border-"
            "radius:50%}"
         << ".healthy{background:#153d35;color:#7ff0c4}.healthy:before{background:#44d7a8}"
         << ".warning{background:#473915;color:#ffd877}.warning:before{background:#f3b61f}"
         << ".critical{background:#4b2517;color:#ffad82}.critical:before{background:#f46f3c}"
         << ".offline{background:#4b1f2b;color:#ff9bb8}.offline:before{background:#f34b7b}"
         << ".unknown{background:#283349;color:#c8d4e8}.unknown:before{background:#8392aa}"
         << ".mono{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-size:13px}"
         << ".detail{color:var(--muted);max-width:260px;white-space:nowrap;overflow:hidden;"
            "text-overflow:ellipsis}footer{color:var(--muted);margin-top:16px;font-size:12px}"
         << "</style></head><body><main>\n"
         << "<h1>NetWatch<span style=\"color:var(--accent)\">6</span></h1>\n"
         << "<p class=\"subtitle\">Zentrale Sicht auf die IPv6-Infrastruktur · Stand "
         << htmlEscape(formatTimestamp(std::chrono::system_clock::now())) << "</p>\n"
         << "<section class=\"cards\">\n";

    const auto count = [&counts](HealthStatus status) {
        const auto iterator = counts.find(status);
        return iterator == counts.end() ? std::size_t{0} : iterator->second;
    };
    const std::optional<double> averageLatency =
        latencyCount > 0 ? std::optional<double>(latencyTotal / static_cast<double>(latencyCount))
                         : std::nullopt;
    html << "<div class=\"card\"><span>Geräte</span><strong>" << latest.size() << "</strong></div>"
         << "<div class=\"card\"><span>Online</span><strong>" << count(HealthStatus::Healthy)
         << "</strong></div>"
         << "<div class=\"card\"><span>Warnung/Kritisch</span><strong>"
         << count(HealthStatus::Warning) + count(HealthStatus::Critical) << "</strong></div>"
         << "<div class=\"card\"><span>Offline</span><strong>" << count(HealthStatus::Offline)
         << "</strong></div>"
         << "<div class=\"card\"><span>Ø Latenz</span><strong>"
         << htmlEscape(formatNumber(averageLatency, " ms")) << "</strong></div>"
         << "</section>\n<div class=\"table-wrap\"><table><thead><tr>"
         << "<th>Status</th><th>Gerät</th><th>Standort / Rolle</th><th>IPv6</th>"
         << "<th>Latenz</th><th>CPU</th><th>RAM</th><th>Disk</th><th>Verfügbarkeit</th>"
         << "<th>Hinweis</th></tr></thead><tbody>\n";

    for (const auto& measurement : sorted) {
        const auto item = availability.find(measurement.device.name);
        const AvailabilitySummary deviceAvailability =
            item == availability.end() ? AvailabilitySummary{} : item->second;
        html << "<tr><td><span class=\"badge " << statusClass(measurement.status) << "\">"
             << htmlEscape(statusLabel(measurement.status)) << "</span></td>"
             << "<td><strong>" << htmlEscape(measurement.device.name) << "</strong><br><small>"
             << htmlEscape(formatTimestamp(measurement.timestamp)) << "</small></td>"
             << "<td>" << htmlEscape(measurement.device.location) << "<br><small>"
             << htmlEscape(measurement.device.role) << "</small></td>"
             << "<td class=\"mono\">" << htmlEscape(measurement.device.ipv6Address) << "</td>"
             << "<td>" << htmlEscape(formatNumber(measurement.probe.latencyMs, " ms")) << "</td>"
             << "<td>" << htmlEscape(formatMetric(measurement.metrics, &ServerMetrics::cpuPercent))
             << "</td><td>"
             << htmlEscape(formatMetric(measurement.metrics, &ServerMetrics::memoryPercent))
             << "</td><td>"
             << htmlEscape(formatMetric(measurement.metrics, &ServerMetrics::diskPercent))
             << "</td><td>" << htmlEscape(availabilityText(deviceAvailability)) << "</td>"
             << "<td class=\"detail\" title=\"" << htmlEscape(measurement.probe.detail) << "\">"
             << htmlEscape(measurement.probe.detail) << "</td></tr>\n";
    }
    if (sorted.empty()) {
        html << "<tr><td colspan=\"10\">Keine aktiven Geräte konfiguriert.</td></tr>\n";
    }
    html << "</tbody></table></div><footer>Automatisch erzeugt durch NetWatch6. "
            "Die Seite aktualisiert sich alle 30 Sekunden.</footer></main></body></html>\n";

    writeOutputFile(outputPath, html.str());
}

} // namespace netwatch6
