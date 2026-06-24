#include "aether/benchmark/statistics.h"

#include <algorithm>
#include <numeric>
#include <span>
#include <vector>

namespace aether::benchmark {

BenchmarkResult Statistics::compute(
    std::string_view name,
    const std::vector<engine::ReadResult>& results,
    size_t block_size,
    size_t queue_depth,
    std::chrono::microseconds wall_time)
{
    BenchmarkResult r;
    r.engine_name = std::string(name);
    r.block_size = block_size;
    r.queue_depth = queue_depth;

    if (results.empty()) {
        return r;
    }

    size_t total_bytes = 0;
    std::vector<double> latencies_us;
    latencies_us.reserve(results.size());

    for (const auto& result : results) {
        total_bytes += result.bytes_read;
        latencies_us.push_back(
            std::chrono::duration<double, std::micro>(
                result.latency).count());
    }

    r.total_bytes = total_bytes;
    r.total_ops = results.size();

    std::sort(latencies_us.begin(), latencies_us.end());

    double wall_seconds = std::chrono::duration<double>(wall_time).count();
    if (wall_seconds > 0.0) {
        r.throughput_mbps =
            (static_cast<double>(total_bytes) / (1024.0 * 1024.0))
            / wall_seconds;
    }

    r.avg_latency_us =
        std::accumulate(latencies_us.begin(), latencies_us.end(), 0.0)
        / static_cast<double>(latencies_us.size());
    r.p50_latency_us = percentile(latencies_us, 50.0);
    r.p95_latency_us = percentile(latencies_us, 95.0);
    r.p99_latency_us = percentile(latencies_us, 99.0);

    return r;
}

double Statistics::percentile(std::vector<double>& sorted, double p) {
    if (sorted.empty()) return 0.0;
    if (sorted.size() == 1) return sorted[0];

    double rank = (p / 100.0) * static_cast<double>(sorted.size() - 1);
    size_t lower = static_cast<size_t>(rank);
    size_t upper = std::min(lower + 1, sorted.size() - 1);
    double frac = rank - static_cast<double>(lower);

    return sorted[lower] * (1.0 - frac) + sorted[upper] * frac;
}

} // namespace aether::benchmark
