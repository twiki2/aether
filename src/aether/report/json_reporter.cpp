#include "aether/report/json_reporter.h"

#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace aether::report {

void JsonReporter::save(
    std::span<const benchmark::BenchmarkResult> results,
    const std::string& path)
{
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open output file: " + path);
    }

    file << std::fixed << std::setprecision(4);
    file << "{\n";
    file << "  \"benchmark\": \"aether\",\n";
    file << "  \"results\": [\n";

    for (size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        file << "    {\n";
        file << "      \"engine\": \"" << r.engine_name << "\",\n";
        file << "      \"block_size\": " << r.block_size << ",\n";
        file << "      \"queue_depth\": " << r.queue_depth << ",\n";
        file << "      \"total_bytes\": " << r.total_bytes << ",\n";
        file << "      \"total_ops\": " << r.total_ops << ",\n";
        file << "      \"throughput_mbs\": " << r.throughput_mbps << ",\n";
        file << "      \"avg_latency_us\": " << r.avg_latency_us << ",\n";
        file << "      \"p50_latency_us\": " << r.p50_latency_us << ",\n";
        file << "      \"p95_latency_us\": " << r.p95_latency_us << ",\n";
        file << "      \"p99_latency_us\": " << r.p99_latency_us << "\n";
        file << "    }";
        if (i < results.size() - 1) {
            file << ",";
        }
        file << "\n";
    }

    file << "  ]\n";
    file << "}\n";
}

} // namespace aether::report
