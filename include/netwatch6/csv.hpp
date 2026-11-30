#pragma once

#include <string>
#include <vector>

namespace netwatch6 {

std::vector<std::string> parseCsvRow(const std::string& line);
std::string encodeCsvField(const std::string& value);
std::string trim(const std::string& value);
std::string lowercase(std::string value);
bool parseBoolean(const std::string& value);

} // namespace netwatch6
