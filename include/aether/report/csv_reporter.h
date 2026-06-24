#pragma once

#include "aether/benchmark/statistics.h"

#include <span>
#include <string>

namespace aether::report {

class CsvReporter {
public:
    static void save(std::span<const benchmark::BenchmarkResult> results,
                     const std::string& path);

private:
    CsvReporter() = default;
};

} // namespace aether::report
