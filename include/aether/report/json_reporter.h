#pragma once

#include "aether/benchmark/statistics.h"

#include <span>
#include <string>

namespace aether::report {

class JsonReporter {
public:
    static void save(std::span<const benchmark::BenchmarkResult> results,
                     const std::string& path);

private:
    JsonReporter() = default;
};

} // namespace aether::report
