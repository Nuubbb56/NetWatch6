#include "netwatch6/output_file.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <stdexcept>
#include <system_error>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>

#include <fcntl.h>
#include <unistd.h>
#endif

namespace netwatch6 {
namespace {

constexpr std::size_t outputWriteChunk = 1048576;

bool writeExclusiveFile(const std::filesystem::path& path, const std::string& content) {
#ifdef _WIN32
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        if (error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS) {
            return false;
        }
        throw std::runtime_error(
            "Ausgabe-Tempdatei kann nicht erstellt werden: " +
            std::error_code(static_cast<int>(error), std::system_category()).message());
    }
    DWORD writeError = ERROR_SUCCESS;
    std::size_t offset = 0;
    while (offset < content.size()) {
        const DWORD chunk =
            static_cast<DWORD>(std::min<std::size_t>(content.size() - offset, outputWriteChunk));
        DWORD written = 0;
        if (!WriteFile(file, content.data() + offset, chunk, &written, nullptr) || written == 0) {
            writeError = GetLastError();
            if (writeError == ERROR_SUCCESS) {
                writeError = ERROR_WRITE_FAULT;
            }
            break;
        }
        offset += written;
    }
    if (writeError == ERROR_SUCCESS && !FlushFileBuffers(file)) {
        writeError = GetLastError();
    }
    if (!CloseHandle(file) && writeError == ERROR_SUCCESS) {
        writeError = GetLastError();
    }
    if (writeError != ERROR_SUCCESS) {
        DeleteFileW(path.c_str());
        throw std::runtime_error(
            "Ausgabe-Tempdatei wurde nicht vollstaendig geschrieben: " +
            std::error_code(static_cast<int>(writeError), std::system_category()).message());
    }
#else
    const int descriptor =
        open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, S_IRUSR | S_IWUSR);
    if (descriptor < 0) {
        if (errno == EEXIST) {
            return false;
        }
        throw std::runtime_error("Ausgabe-Tempdatei kann nicht erstellt werden: " +
                                 std::error_code(errno, std::generic_category()).message());
    }
    int writeError = 0;
    std::size_t offset = 0;
    while (offset < content.size()) {
        const ssize_t written = write(descriptor, content.data() + offset, content.size() - offset);
        if (written > 0) {
            offset += static_cast<std::size_t>(written);
        } else if (written < 0 && errno == EINTR) {
            continue;
        } else {
            writeError = written == 0 ? EIO : errno;
            break;
        }
    }
    if (writeError == 0 && fsync(descriptor) != 0) {
        writeError = errno;
    }
    if (close(descriptor) != 0 && writeError == 0) {
        writeError = errno;
    }
    if (writeError != 0) {
        unlink(path.c_str());
        throw std::runtime_error("Ausgabe-Tempdatei wurde nicht vollstaendig geschrieben: " +
                                 std::error_code(writeError, std::generic_category()).message());
    }
#endif
    return true;
}

} // namespace

void writeOutputFile(const std::filesystem::path& outputPath, const std::string& content) {
    if (!outputPath.parent_path().empty()) {
        std::filesystem::create_directories(outputPath.parent_path());
    }

    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto threadToken = std::hash<std::thread::id>{}(std::this_thread::get_id());
    std::filesystem::path temporary;
    bool created = false;
    for (unsigned int attempt = 0; attempt < 32; ++attempt) {
#ifdef _WIN32
        const std::wstring temporaryName =
            outputPath.filename().native() + L".tmp." + std::to_wstring(nonce) + L"." +
            std::to_wstring(threadToken) + L"." + std::to_wstring(attempt);
#else
        const std::string temporaryName =
            outputPath.filename().native() + ".tmp." + std::to_string(nonce) + "." +
            std::to_string(threadToken) + "." + std::to_string(attempt);
#endif
        temporary = outputPath.parent_path() / std::filesystem::path(temporaryName);
        if (writeExclusiveFile(temporary, content)) {
            created = true;
            break;
        }
    }
    if (!created) {
        throw std::runtime_error(
            "Ausgabe-Tempdatei konnte nach mehreren Versuchen nicht reserviert werden");
    }

    std::error_code error;
#ifdef _WIN32
    if (!MoveFileExW(temporary.c_str(), outputPath.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = std::error_code(static_cast<int>(GetLastError()), std::system_category());
    }
#else
    std::filesystem::rename(temporary, outputPath, error);
#endif
    if (error) {
        std::error_code cleanupError;
        std::filesystem::remove(temporary, cleanupError);
        throw std::runtime_error("Ausgabedatei konnte nicht aktiviert werden: " + error.message());
    }
}

} // namespace netwatch6
