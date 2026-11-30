#pragma once

#include <filesystem>
#include <memory>
#include <mutex>
#include <vector>

#include "netwatch6/types.hpp"

namespace netwatch6 {

enum class StorageBackend { Csv, Sqlite };

class IMeasurementStore {
  public:
    virtual ~IMeasurementStore() = default;
    virtual void append(const std::vector<Measurement>& measurements) = 0;
    virtual std::vector<Measurement> readAll() const = 0;
    virtual AvailabilityByDevice readAvailability() const = 0;
};

class CsvMeasurementStore final : public IMeasurementStore {
  public:
    explicit CsvMeasurementStore(std::filesystem::path path);
    void append(const std::vector<Measurement>& measurements) override;
    std::vector<Measurement> readAll() const override;
    AvailabilityByDevice readAvailability() const override;

  private:
    std::filesystem::path path_;
    mutable std::mutex mutex_;
};

std::unique_ptr<IMeasurementStore> makeMeasurementStore(StorageBackend backend,
                                                        const std::filesystem::path& path);

bool sqliteSupportAvailable();

} // namespace netwatch6
