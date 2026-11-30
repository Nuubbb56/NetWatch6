#pragma once

#include "netwatch6/measurement_store.hpp"

namespace netwatch6 {

class SqliteMeasurementStore final : public IMeasurementStore {
  public:
    explicit SqliteMeasurementStore(std::filesystem::path path);
    ~SqliteMeasurementStore() override;

    SqliteMeasurementStore(const SqliteMeasurementStore&) = delete;
    SqliteMeasurementStore& operator=(const SqliteMeasurementStore&) = delete;

    void append(const std::vector<Measurement>& measurements) override;
    std::vector<Measurement> readAll() const override;
    AvailabilityByDevice readAvailability() const override;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace netwatch6
