#pragma once

#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>

#include "netwatch6/measurement_store.hpp"
#include "netwatch6/network_probe.hpp"

namespace netwatch6 {

struct ApplicationOptions {
    std::filesystem::path devicesPath{"config/devices.csv"};
    std::filesystem::path metricsPath{"config/server_metrics.csv"};
    std::filesystem::path storagePath{"data/measurements.csv"};
    std::filesystem::path dashboardPath{"dashboard/index.html"};
    std::filesystem::path logPath{"logs/netwatch6.log"};
    std::optional<std::filesystem::path> statusJsonPath;
    std::optional<unsigned int> piExporterPort;
    StorageBackend storageBackend{StorageBackend::Csv};
    std::chrono::milliseconds timeout{1500};
    std::chrono::seconds interval{0};
    unsigned int iterations{1};
    unsigned int maxParallel{8};
    bool simulationMode{false};
    bool dashboardEnabled{true};
    bool metricsFileRequired{false};
};

void validateApplicationOptions(const ApplicationOptions& options);

class Application {
  public:
    explicit Application(ApplicationOptions options);
    Application(ApplicationOptions options, std::unique_ptr<INetworkProbe> probe,
                std::unique_ptr<IMeasurementStore> store);

    int run();

  private:
    enum class IterationResult { Completed, Stopped, InfrastructureUnavailable };

    IterationResult runIteration();

    ApplicationOptions options_;
    std::unique_ptr<INetworkProbe> probe_;
    std::unique_ptr<IMeasurementStore> store_;
};

} // namespace netwatch6
