#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "netwatch6/types.hpp"

namespace netwatch6 {

class ConfigLoader {
  public:
    static std::vector<Device> loadDevices(const std::filesystem::path& path);
    static std::unordered_map<std::string, ServerMetrics>
    loadServerMetrics(const std::filesystem::path& path, bool missingFileIsAllowed = true);
};

} // namespace netwatch6
