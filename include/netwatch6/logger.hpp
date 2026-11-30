#pragma once

#include <filesystem>
#include <mutex>
#include <string>

namespace netwatch6 {

class Logger {
  public:
    explicit Logger(std::filesystem::path path);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);

  private:
    void write(const char* level, const std::string& message);

    std::filesystem::path path_;
    std::mutex mutex_;
};

} // namespace netwatch6
