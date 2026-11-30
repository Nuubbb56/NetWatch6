#pragma once

#include <chrono>
#include <memory>
#include <string>

#include "netwatch6/types.hpp"

namespace netwatch6 {

class INetworkProbe {
  public:
    virtual ~INetworkProbe() = default;
    // Implementierungen muessen gleichzeitige Aufrufe dieser Funktion unterstuetzen.
    virtual ProbeResult probe(const Device& device, std::chrono::milliseconds timeout) = 0;
};

class SystemPingProbe final : public INetworkProbe {
  public:
    ProbeResult probe(const Device& device, std::chrono::milliseconds timeout) override;

    static std::optional<double> parseLatency(const std::string& pingOutput);
};

class SimulationProbe final : public INetworkProbe {
  public:
    ProbeResult probe(const Device& device, std::chrono::milliseconds timeout) override;
};

std::unique_ptr<INetworkProbe> makeNetworkProbe(bool simulationMode);

} // namespace netwatch6
