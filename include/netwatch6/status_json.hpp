#pragma once

#include <filesystem>
#include <vector>

#include "netwatch6/types.hpp"

namespace netwatch6 {

void writeStatusJson(const std::filesystem::path& path,
                     const std::vector<Measurement>& measurements, bool simulated);

} // namespace netwatch6
