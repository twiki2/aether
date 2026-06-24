#include "aether/report/csv_reporter.h"

#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace aether::report {

void CsvReporter::save(
    std::span<const benchmark::BenchmarkResult> results,
    const std::string& path)
{
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open output file: " + path);
    }

    file << std::fixed << std::setprecision(4);
    file << "engine,block_size,queue_depth,total_bytes,total_ops,"
            "throughput_mbs,avg_latency_us,p50_latency_us,"
            "p95_latency_us,p99_latency_us\n";

    for (const auto& r : results) {
        file << r.engine_name << ","
             << r.block_size << ","
             << r.queue_depth << ","
             << r.total_bytes << ","
             << r.total_ops << ","
             << r.throughput_mbps << ","
             << r.avg_latency_us << ","
             << r.p50_latency_us << ","
             << r.p95_latency_us << ","
             << r.p99_latency_us << "\n";
    }
}

} // namespace aether::report
