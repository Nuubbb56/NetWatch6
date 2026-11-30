#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include <curl/curl.h>

#include "netwatch6/ipv6.hpp"
#include "netwatch6/pi_metrics.hpp"

namespace netwatch6 {
namespace {

constexpr std::size_t maxResponseSize = 1024 * 1024;

struct HttpResponse {
    std::string body;
    double latencyMs{0};
    ProbeError error{ProbeError::None};
    std::string detail;
};

class CurlRuntime {
  public:
    CurlRuntime() {
        if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
            throw std::runtime_error("libcurl konnte nicht initialisiert werden");
        }
    }
    ~CurlRuntime() {
        curl_global_cleanup();
    }
    CurlRuntime(const CurlRuntime&) = delete;
    CurlRuntime& operator=(const CurlRuntime&) = delete;
};

std::size_t receive(char* bytes, std::size_t size, std::size_t count, void* state) noexcept {
    auto& body = *static_cast<std::string*>(state);
    const auto available = maxResponseSize - body.size();
    if (size == 0 || count > available / size) {
        return 0;
    }
    try {
        body.append(bytes, size * count);
        return size * count;
    } catch (...) {
        return 0;
    }
}

template <typename T> void setOption(CURL* handle, CURLoption option, T value) {
    if (curl_easy_setopt(handle, option, value) != CURLE_OK) {
        throw std::runtime_error("Node-Exporter-HTTP-Client konnte nicht konfiguriert werden");
    }
}

std::string metricsUrl(const Device& device, unsigned int port) {
    if (!isValidIpv6Address(device.ipv6Address) || port == 0 || port > 65535) {
        throw std::invalid_argument("Node Exporter erfordert eine gueltige IPv6-Adresse und Port");
    }
    std::string literal = device.ipv6Address;
    const auto zone = literal.find('%');
    if (zone != std::string::npos) {
        literal.insert(zone + 1, "25");
    }
    return "http://[" + literal + "]:" + std::to_string(port) +
           "/metrics?collect%5B%5D=cpu&collect%5B%5D=meminfo&collect%5B%5D=filesystem"
           "&collect%5B%5D=stat";
}

HttpResponse fetch(const std::string& url, std::chrono::milliseconds timeout) {
    static const CurlRuntime curlRuntime;
    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle(curl_easy_init(), curl_easy_cleanup);
    if (!handle) {
        throw std::runtime_error("Node-Exporter-HTTP-Client konnte nicht gestartet werden");
    }
    HttpResponse result;
    setOption(handle.get(), CURLOPT_URL, url.c_str());
    setOption(handle.get(), CURLOPT_PROTOCOLS_STR, "http");
    setOption(handle.get(), CURLOPT_PROXY, "");
    setOption(handle.get(), CURLOPT_FOLLOWLOCATION, 0L);
    setOption(handle.get(), CURLOPT_NOSIGNAL, 1L);
    setOption(handle.get(), CURLOPT_TIMEOUT_MS, static_cast<long>(timeout.count()));
    setOption(handle.get(), CURLOPT_WRITEFUNCTION, &receive);
    setOption(handle.get(), CURLOPT_WRITEDATA, &result.body);

    const auto start = std::chrono::steady_clock::now();
    const auto code = curl_easy_perform(handle.get());
    result.latencyMs =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    if (code != CURLE_OK) {
        if (code == CURLE_OPERATION_TIMEDOUT) {
            result.error = ProbeError::Timeout;
        } else if (code == CURLE_COULDNT_CONNECT) {
            result.error = ProbeError::Unreachable;
        } else {
            result.error = ProbeError::InternalError;
        }
        result.detail = std::string("Node Exporter: ") + curl_easy_strerror(code);
        return result;
    }
    long status = 0;
    if (curl_easy_getinfo(handle.get(), CURLINFO_RESPONSE_CODE, &status) != CURLE_OK ||
        status != 200) {
        result.error = ProbeError::InternalError;
        result.detail = "Node Exporter: HTTP " + std::to_string(status) + " statt HTTP 200";
    }
    return result;
}

} // namespace

PiExporterResult readPiExporter(const Device& device, unsigned int port,
                                std::chrono::milliseconds timeout) {
    const std::string url = metricsUrl(device, port);
    const auto first = fetch(url, timeout);
    if (first.error != ProbeError::None) {
        return {{false, std::nullopt, first.error, first.detail}, std::nullopt};
    }
    std::this_thread::sleep_for(std::chrono::seconds(1));
    const auto second = fetch(url, timeout);
    if (second.error != ProbeError::None) {
        return {{false, std::nullopt, second.error, second.detail}, std::nullopt};
    }
    try {
        return {{true, second.latencyMs, ProbeError::None, "Node Exporter: CPU, RAM und Root"},
                calculatePiMetrics(first.body, second.body)};
    } catch (const std::exception& error) {
        return {{true, second.latencyMs, ProbeError::InternalError,
                 std::string("Node Exporter antwortet, Messwerte unvollstaendig: ") + error.what()},
                std::nullopt};
    }
}

} // namespace netwatch6
