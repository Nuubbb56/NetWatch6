#pragma once

#include <string_view>

#include "netwatch6/types.hpp"

namespace netwatch6 {

// Convert two Prometheus Node Exporter samples into a single host measurement.
ServerMetrics calculatePiMetrics(std::string_view first, std::string_view second);

struct PiExporterResult {
    ProbeResult probe;
    std::optional<ServerMetrics> metrics;
};

PiExporterResult readPiExporter(const Device& device, unsigned int port,
                                std::chrono::milliseconds timeout);

} // namespace netwatch6
