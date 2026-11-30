#pragma once

#include <filesystem>
#include <vector>

#include "netwatch6/types.hpp"

namespace netwatch6 {

class DashboardGenerator {
  public:
    static void write(const std::filesystem::path& outputPath,
                      const std::vector<Measurement>& latest,
                      const AvailabilityByDevice& availability);
};

} // namespace netwatch6
