#pragma once

#include <filesystem>
#include <string>

namespace netwatch6 {

void writeOutputFile(const std::filesystem::path& outputPath, const std::string& content);

} // namespace netwatch6
