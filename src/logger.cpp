#include "netwatch6/logger.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include "netwatch6/types.hpp"

namespace netwatch6 {

Logger::Logger(std::filesystem::path path) : path_(std::move(path)) {}

void Logger::info(const std::string& message) {
    write("INFO", message);
}

void Logger::warning(const std::string& message) {
    write("WARN", message);
}

void Logger::error(const std::string& message) {
    write("ERROR", message);
}

void Logger::write(const char* level, const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!path_.parent_path().empty()) {
        std::filesystem::create_directories(path_.parent_path());
    }
    const std::string line =
        formatTimestamp(std::chrono::system_clock::now()) + " [" + level + "] " + message;
    std::ofstream output(path_, std::ios::app);
    if (!output) {
        throw std::runtime_error("Logdatei kann nicht geschrieben werden: " + path_.string());
    }
    output << line << '\n';
    output.flush();
    if (!output) {
        throw std::runtime_error("Logeintrag wurde nicht vollstaendig geschrieben: " +
                                 path_.string());
    }
    output.close();
    if (output.fail()) {
        throw std::runtime_error("Logdatei konnte nicht geschlossen werden: " + path_.string());
    }
    if (std::string(level) == "ERROR") {
        std::cerr << line << '\n';
    } else {
        std::cout << line << '\n';
    }
}

} // namespace netwatch6
