#pragma once

#include "aether/engine/engine_base.h"

#include <chrono>
#include <cstddef>
#include <string>
#include <vector>

namespace aether::benchmark {

struct BenchmarkResult {
    std::string engine_name;
    size_t block_size{0};
    size_t queue_depth{0};
    size_t total_bytes{0};
    size_t total_ops{0};
    double throughput_mbps{0.0};
    double avg_latency_us{0.0};
    double p50_latency_us{0.0};
    double p95_latency_us{0.0};
    double p99_latency_us{0.0};
};

class Statistics {
public:
    static BenchmarkResult compute(
        std::string_view name,
        const std::vector<engine::ReadResult>& results,
        size_t block_size,
        size_t queue_depth,
        std::chrono::microseconds wall_time);

    static double percentile(std::vector<double>& sorted, double p);

private:
    Statistics() = default;
};

} // namespace aether::benchmark
