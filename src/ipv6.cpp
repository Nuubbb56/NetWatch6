#include "netwatch6/ipv6.hpp"

#include <algorithm>
#include <array>
#include <cctype>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#endif

namespace netwatch6 {
namespace {

bool validScope(const std::string& scope) {
    return !scope.empty() && std::all_of(scope.begin(), scope.end(), [](unsigned char character) {
        return std::isalnum(character) != 0 || character == '_' || character == '-' ||
               character == '.';
    });
}

} // namespace

bool isValidIpv6Address(const std::string& address) {
    if (address.empty() || address.find_first_of(" \t\r\n\"'") != std::string::npos) {
        return false;
    }

    std::string literal = address;
    const auto percentPosition = literal.find('%');
    if (percentPosition != std::string::npos) {
        if (literal.find('%', percentPosition + 1) != std::string::npos ||
            !validScope(literal.substr(percentPosition + 1))) {
            return false;
        }
        literal.erase(percentPosition);
    }

    if (literal.empty()) {
        return false;
    }

    std::array<unsigned char, 16> bytes{};
#ifdef _WIN32
    return InetPtonA(AF_INET6, literal.c_str(), bytes.data()) == 1;
#else
    return inet_pton(AF_INET6, literal.c_str(), bytes.data()) == 1;
#endif
}

} // namespace netwatch6
