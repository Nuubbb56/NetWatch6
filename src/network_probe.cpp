#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "netwatch6/network_probe.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <regex>
#include <sstream>
#include <thread>
#include <vector>

#include "netwatch6/ipv6.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <csignal>

#include <fcntl.h>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
#endif

namespace netwatch6 {
namespace {

constexpr std::size_t maxCapturedOutput = 65536;

struct ProcessResult {
    bool started{false};
    bool timedOut{false};
    bool toolMissing{false};
    int exitCode{-1};
    std::string output;
    std::string error;
};

std::string compactOutput(const std::string& value) {
    std::string compact;
    compact.reserve(std::min<std::size_t>(value.size(), 400));
    bool lastWasSpace = false;
    for (const unsigned char character : value) {
        const bool whitespace =
            character == '\r' || character == '\n' || character == '\t' || character == ' ';
        if (whitespace) {
            if (!lastWasSpace && !compact.empty()) {
                compact.push_back(' ');
            }
            lastWasSpace = true;
        } else {
            compact.push_back(static_cast<char>(character));
            lastWasSpace = false;
        }
        if (compact.size() >= 400) {
            compact += "...";
            break;
        }
    }
    return compact;
}

#ifdef _WIN32

std::wstring widenAscii(const std::string& value) {
    return std::wstring(value.begin(), value.end());
}

ProcessResult executePing(const std::string& address, std::chrono::milliseconds timeout) {
    ProcessResult result;
    wchar_t systemDirectory[MAX_PATH + 1]{};
    const UINT length = GetSystemDirectoryW(systemDirectory, MAX_PATH);
    if (length == 0 || length > MAX_PATH) {
        result.error = "Windows-Systemverzeichnis konnte nicht ermittelt werden";
        return result;
    }
    const std::wstring executable = std::wstring(systemDirectory) + L"\\PING.EXE";

    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;
    HANDLE readPipe = nullptr;
    HANDLE writePipe = nullptr;
    if (!CreatePipe(&readPipe, &writePipe, &security, 0)) {
        result.error = "Ausgabepipe konnte nicht erstellt werden";
        return result;
    }
    if (!SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0)) {
        CloseHandle(readPipe);
        CloseHandle(writePipe);
        result.error = "Ausgabepipe konnte nicht konfiguriert werden";
        return result;
    }
    HANDLE nullInput = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                   &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (nullInput == INVALID_HANDLE_VALUE) {
        CloseHandle(readPipe);
        CloseHandle(writePipe);
        result.error = "NUL-Eingabehandle konnte nicht geoeffnet werden";
        return result;
    }

    const long long timeoutCount = std::max<long long>(1, timeout.count());
    std::wstring commandLine = L"\"" + executable + L"\" -6 -n 1 -w " +
                               std::to_wstring(timeoutCount) + L" \"" + widenAscii(address) + L"\"";
    std::vector<wchar_t> mutableCommand(commandLine.begin(), commandLine.end());
    mutableCommand.push_back(L'\0');

    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdOutput = writePipe;
    startup.StartupInfo.hStdError = writePipe;
    startup.StartupInfo.hStdInput = nullInput;

    SIZE_T attributeSize = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeSize);
    std::vector<unsigned char> attributeStorage(attributeSize);
    startup.lpAttributeList =
        reinterpret_cast<PPROC_THREAD_ATTRIBUTE_LIST>(attributeStorage.data());
    if (!InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &attributeSize)) {
        CloseHandle(readPipe);
        CloseHandle(writePipe);
        CloseHandle(nullInput);
        result.error = "Prozessattributliste konnte nicht erstellt werden";
        return result;
    }
    HANDLE inheritedHandles[] = {writePipe, nullInput};
    if (!UpdateProcThreadAttribute(startup.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                   static_cast<void*>(inheritedHandles), sizeof(inheritedHandles),
                                   nullptr, nullptr)) {
        DeleteProcThreadAttributeList(startup.lpAttributeList);
        CloseHandle(readPipe);
        CloseHandle(writePipe);
        CloseHandle(nullInput);
        result.error = "Prozesshandles konnten nicht begrenzt werden";
        return result;
    }
    PROCESS_INFORMATION process{};

    const BOOL created = CreateProcessW(executable.c_str(), mutableCommand.data(), nullptr, nullptr,
                                        TRUE, CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
                                        nullptr, nullptr, &startup.StartupInfo, &process);
    const DWORD createError = created ? ERROR_SUCCESS : GetLastError();
    DeleteProcThreadAttributeList(startup.lpAttributeList);
    CloseHandle(writePipe);
    CloseHandle(nullInput);
    if (!created) {
        CloseHandle(readPipe);
        result.toolMissing =
            createError == ERROR_FILE_NOT_FOUND || createError == ERROR_PATH_NOT_FOUND;
        result.error = "PING.EXE konnte nicht gestartet werden (Windows-Fehler " +
                       std::to_string(createError) + ")";
        return result;
    }
    result.started = true;

    std::array<char, 4096> buffer{};
    auto drainAvailable = [&]() {
        while (true) {
            DWORD available = 0;
            if (!PeekNamedPipe(readPipe, nullptr, 0, nullptr, &available, nullptr)) {
                const DWORD error = GetLastError();
                if (error == ERROR_BROKEN_PIPE) {
                    return true;
                }
                result.error = "Ping-Ausgabe konnte nicht abgefragt werden (Windows-Fehler " +
                               std::to_string(error) + ")";
                return false;
            }
            if (available == 0) {
                return true;
            }
            const DWORD chunk = std::min<DWORD>(available, static_cast<DWORD>(buffer.size()));
            DWORD bytesRead = 0;
            if (!ReadFile(readPipe, buffer.data(), chunk, &bytesRead, nullptr)) {
                const DWORD error = GetLastError();
                if (error == ERROR_BROKEN_PIPE) {
                    return true;
                }
                result.error = "Ping-Ausgabe konnte nicht gelesen werden (Windows-Fehler " +
                               std::to_string(error) + ")";
                return false;
            }
            if (bytesRead == 0) {
                return true;
            }
            if (result.output.size() < maxCapturedOutput) {
                const std::size_t remaining = maxCapturedOutput - result.output.size();
                result.output.append(buffer.data(), std::min<std::size_t>(bytesRead, remaining));
            }
        }
    };

    const auto deadline = std::chrono::steady_clock::now() + timeout;
    bool processFinished = false;
    while (!processFinished) {
        if (!drainAvailable()) {
            break;
        }
        const DWORD waitResult = WaitForSingleObject(process.hProcess, 10);
        if (waitResult == WAIT_OBJECT_0) {
            processFinished = true;
            break;
        }
        if (waitResult == WAIT_FAILED) {
            result.error = "Ping-Prozess konnte nicht abgewartet werden (Windows-Fehler " +
                           std::to_string(GetLastError()) + ")";
            break;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            result.timedOut = true;
            break;
        }
    }

    if (!processFinished) {
        if (WaitForSingleObject(process.hProcess, 0) == WAIT_OBJECT_0) {
            processFinished = true;
        }
    }
    if (!processFinished) {
        if (!TerminateProcess(process.hProcess, result.timedOut ? 124U : 125U)) {
            if (result.error.empty()) {
                result.error = "Ping-Prozess konnte nicht beendet werden (Windows-Fehler " +
                               std::to_string(GetLastError()) + ")";
            }
        }
        const DWORD terminated = WaitForSingleObject(process.hProcess, 1000);
        if (terminated != WAIT_OBJECT_0 && result.error.empty()) {
            result.error = "Ping-Prozess blieb nach Abbruch aktiv";
        }
        processFinished = terminated == WAIT_OBJECT_0;
    }

    drainAvailable();
    DWORD exitCode = STILL_ACTIVE;
    if (processFinished && GetExitCodeProcess(process.hProcess, &exitCode) &&
        exitCode != STILL_ACTIVE) {
        result.exitCode = static_cast<int>(exitCode);
    } else if (result.error.empty() && !result.timedOut) {
        result.error = "Exit-Code des Ping-Prozesses konnte nicht ermittelt werden";
    }

    CloseHandle(readPipe);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return result;
}

#else

std::string trustedPingExecutable() {
#ifdef __APPLE__
    constexpr std::array<const char*, 2> candidates{"/sbin/ping6", "/usr/sbin/ping6"};
#else
    constexpr std::array<const char*, 4> candidates{"/usr/bin/ping", "/bin/ping", "/usr/sbin/ping",
                                                    "/sbin/ping"};
#endif
    for (const char* candidate : candidates) {
        if (access(candidate, X_OK) == 0) {
            return candidate;
        }
    }
    return {};
}

void drainPipe(int descriptor, std::string& output) {
    std::array<char, 4096> buffer{};
    while (true) {
        const ssize_t count = read(descriptor, buffer.data(), buffer.size());
        if (count > 0) {
            if (output.size() < maxCapturedOutput) {
                const std::size_t remaining = maxCapturedOutput - output.size();
                output.append(buffer.data(),
                              std::min<std::size_t>(static_cast<std::size_t>(count), remaining));
            }
        } else if (count == -1 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }
}

ProcessResult executePing(const std::string& address, std::chrono::milliseconds timeout) {
    ProcessResult result;
    const std::string executable = trustedPingExecutable();
    if (executable.empty()) {
        result.toolMissing = true;
        result.error =
            "Kein ausfuehrbares Ping-Programm an einem vertrauenswuerdigen Pfad gefunden";
        return result;
    }
    static std::mutex spawnMutex;
    std::unique_lock<std::mutex> spawnLock(spawnMutex);
    int outputPipe[2]{};
#ifdef __linux__
    if (pipe2(outputPipe, O_CLOEXEC | O_NONBLOCK) != 0) {
#else
    if (pipe(outputPipe) != 0) {
#endif
        result.error =
            std::string("Ausgabepipe konnte nicht erstellt werden: ") + std::strerror(errno);
        return result;
    }
    for (std::size_t index = 0; index < 2; ++index) {
        if (outputPipe[index] > STDERR_FILENO) {
            continue;
        }
#ifdef F_DUPFD_CLOEXEC
        const int replacement = fcntl(outputPipe[index], F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
#else
        const int replacement = fcntl(outputPipe[index], F_DUPFD, STDERR_FILENO + 1);
#endif
        if (replacement < 0) {
            const int errorNumber = errno;
            close(outputPipe[0]);
            close(outputPipe[1]);
            result.error = std::string("Pipe-Deskriptor konnte nicht abgesichert werden: ") +
                           std::strerror(errorNumber);
            return result;
        }
#ifndef F_DUPFD_CLOEXEC
        const int replacementFlags = fcntl(replacement, F_GETFD, 0);
        if (replacementFlags < 0 ||
            fcntl(replacement, F_SETFD, replacementFlags | FD_CLOEXEC) != 0) {
            const int errorNumber = errno;
            close(replacement);
            close(outputPipe[0]);
            close(outputPipe[1]);
            result.error = std::string("Pipe-Deskriptor konnte nicht abgesichert werden: ") +
                           std::strerror(errorNumber);
            return result;
        }
#endif
        close(outputPipe[index]);
        outputPipe[index] = replacement;
    }
#ifndef __linux__
    for (const int descriptor : outputPipe) {
        const int descriptorFlags = fcntl(descriptor, F_GETFD, 0);
        if (descriptorFlags < 0 || fcntl(descriptor, F_SETFD, descriptorFlags | FD_CLOEXEC) != 0) {
            const int errorNumber = errno;
            close(outputPipe[0]);
            close(outputPipe[1]);
            result.error =
                std::string("Pipe konnte nicht abgesichert werden: ") + std::strerror(errorNumber);
            return result;
        }
    }
    const int originalFlags = fcntl(outputPipe[0], F_GETFL, 0);
    if (originalFlags < 0 || fcntl(outputPipe[0], F_SETFL, originalFlags | O_NONBLOCK) != 0) {
        const int errorNumber = errno;
        close(outputPipe[0]);
        close(outputPipe[1]);
        result.error = std::string("Pipe konnte nicht nichtblockierend gesetzt werden: ") +
                       std::strerror(errorNumber);
        return result;
    }
#endif

#ifdef __APPLE__
    const std::string timeoutValue = std::to_string(std::max<long long>(1, timeout.count()));
    std::vector<std::string> argumentValues{executable, "-n",         "-c",   "1",
                                            "-W",       timeoutValue, address};
#else
    const long long seconds = std::max<long long>(1, (timeout.count() + 999) / 1000);
    const std::string timeoutValue = std::to_string(seconds);
    std::vector<std::string> argumentValues{executable, "-6", "-n",         "-c",
                                            "1",        "-W", timeoutValue, address};
#endif

    std::vector<char*> arguments;
    arguments.reserve(argumentValues.size() + 1);
    for (auto& value : argumentValues) {
        arguments.push_back(value.data());
    }
    arguments.push_back(nullptr);

    posix_spawn_file_actions_t actions{};
    int spawnResult = posix_spawn_file_actions_init(&actions);
    if (spawnResult != 0) {
        close(outputPipe[0]);
        close(outputPipe[1]);
        result.error = std::string("Prozessaktionen konnten nicht erstellt werden: ") +
                       std::strerror(spawnResult);
        return result;
    }
    if (spawnResult == 0) {
        spawnResult = posix_spawn_file_actions_adddup2(&actions, outputPipe[1], STDOUT_FILENO);
    }
    if (spawnResult == 0) {
        spawnResult = posix_spawn_file_actions_adddup2(&actions, outputPipe[1], STDERR_FILENO);
    }
    if (spawnResult == 0) {
        spawnResult = posix_spawn_file_actions_addclose(&actions, outputPipe[0]);
    }
    if (spawnResult == 0) {
        spawnResult = posix_spawn_file_actions_addclose(&actions, outputPipe[1]);
    }

    pid_t child = -1;
    if (spawnResult == 0) {
        spawnResult =
            posix_spawn(&child, executable.c_str(), &actions, nullptr, arguments.data(), environ);
    }
    posix_spawn_file_actions_destroy(&actions);
    if (spawnResult != 0) {
        close(outputPipe[0]);
        close(outputPipe[1]);
        result.toolMissing = spawnResult == ENOENT;
        result.error = std::string("Ping-Prozess konnte nicht gestartet werden: ") +
                       std::strerror(spawnResult);
        return result;
    }

    result.started = true;
    close(outputPipe[1]);
    spawnLock.unlock();

    const auto deadline = std::chrono::steady_clock::now() + timeout;
    int status = 0;
    bool hasStatus = false;
    auto terminateAndReap = [&](const char* operation) {
        if (kill(child, SIGKILL) != 0 && errno != ESRCH && result.error.empty()) {
            result.error = std::string(operation) + ": " + std::strerror(errno);
        }
        pid_t reapResult = -1;
        do {
            reapResult = waitpid(child, &status, 0);
        } while (reapResult < 0 && errno == EINTR);
        if (reapResult == child) {
            hasStatus = true;
        } else if (result.error.empty()) {
            result.error = std::string("Ping-Prozess konnte nicht aufgeraeumt werden: ") +
                           std::strerror(errno);
        }
    };
    while (true) {
        drainPipe(outputPipe[0], result.output);
        const pid_t waitResult = waitpid(child, &status, WNOHANG);
        if (waitResult == child) {
            hasStatus = true;
            break;
        }
        if (waitResult < 0 && errno == EINTR) {
            continue;
        }
        if (waitResult < 0) {
            result.error =
                std::string("Ping-Prozess konnte nicht abgefragt werden: ") + std::strerror(errno);
            terminateAndReap("Ping-Prozess konnte nicht beendet werden");
            break;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            result.timedOut = true;
            terminateAndReap("Ping-Prozess konnte nach Timeout nicht beendet werden");
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    drainPipe(outputPipe[0], result.output);
    close(outputPipe[0]);
    if (hasStatus && WIFEXITED(status)) {
        result.exitCode = WEXITSTATUS(status);
    } else if (hasStatus && WIFSIGNALED(status)) {
        result.exitCode = 128 + WTERMSIG(status);
    }
    return result;
}

#endif

std::uint64_t fnv1a(const std::string& value) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (const unsigned char character : value) {
        hash ^= character;
        hash *= 1099511628211ULL;
    }
    return hash;
}

} // namespace

std::optional<double> SystemPingProbe::parseLatency(const std::string& pingOutput) {
    static const std::regex latencyPattern(R"([=<]\s*([0-9]+(?:[\.,][0-9]+)?)\s*ms)",
                                           std::regex::icase);
    std::smatch match;
    if (!std::regex_search(pingOutput, match, latencyPattern)) {
        return std::nullopt;
    }
    std::string numeric = match[1].str();
    std::replace(numeric.begin(), numeric.end(), ',', '.');
    try {
        double value = std::stod(numeric);
        if (match[0].str().find('<') != std::string::npos && value >= 1.0) {
            value = 0.5;
        }
        return value;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

ProbeResult SystemPingProbe::probe(const Device& device, std::chrono::milliseconds timeout) {
    if (!isValidIpv6Address(device.ipv6Address)) {
        return {false, std::nullopt, ProbeError::InternalError, "Ungueltige IPv6-Adresse"};
    }

    const ProcessResult process = executePing(device.ipv6Address, timeout);
    if (!process.started) {
        return {false, std::nullopt,
                process.toolMissing ? ProbeError::ToolMissing : ProbeError::InternalError,
                process.error};
    }
    if (!process.error.empty()) {
        return {false, std::nullopt, ProbeError::InternalError, process.error};
    }
    if (process.timedOut) {
        return {false, std::nullopt, ProbeError::Timeout,
                "Ping-Prozess hat das Zeitlimit ueberschritten"};
    }
    if (process.exitCode < 0) {
        return {false, std::nullopt, ProbeError::InternalError,
                "Ping-Prozess lieferte keinen gueltigen Exit-Code"};
    }
    if (process.exitCode == 127) {
        return {false, std::nullopt, ProbeError::ToolMissing, compactOutput(process.output)};
    }
    if (process.exitCode > 1) {
        return {false, std::nullopt, ProbeError::InternalError, compactOutput(process.output)};
    }

    ProbeResult result;
    result.reachable = process.exitCode == 0;
    result.latencyMs = parseLatency(process.output);
    result.error = result.reachable ? ProbeError::None : ProbeError::Unreachable;
    result.detail = compactOutput(process.output);
    if (result.detail.empty()) {
        result.detail =
            result.reachable ? "IPv6-Echoantwort empfangen" : "Keine IPv6-Echoantwort empfangen";
    }
    return result;
}

ProbeResult SimulationProbe::probe(const Device& device, std::chrono::milliseconds /*timeout*/) {
    const std::uint64_t hash = fnv1a(device.name + "|" + device.ipv6Address);
    if (hash % 11ULL == 0ULL) {
        return {false, std::nullopt, ProbeError::Timeout,
                "Simulierter Timeout (reproduzierbar aus Geraetedaten)"};
    }
    const double latency = 5.0 + static_cast<double>(hash % 220ULL);
    return {true, latency, ProbeError::None, "Simulierte IPv6-Echoantwort"};
}

std::unique_ptr<INetworkProbe> makeNetworkProbe(bool simulationMode) {
    if (simulationMode) {
        return std::make_unique<SimulationProbe>();
    }
    return std::make_unique<SystemPingProbe>();
}

} // namespace netwatch6
