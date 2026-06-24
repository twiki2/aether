#pragma once

#include "aether/benchmark/statistics.h"

#include <memory>
#include <vector>

namespace aether::cli {
struct Config;
}

namespace aether::benchmark {

class BenchmarkRunner {
public:
    std::vector<BenchmarkResult> run_all(const cli::Config& config);

private:
    BenchmarkResult run_single(
        engine::Engine& engine,
        size_t block_size,
        size_t queue_depth);
};

} // namespace aether::benchmark
