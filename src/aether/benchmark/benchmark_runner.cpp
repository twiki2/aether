#include "aether/benchmark/benchmark_runner.h"
#include "aether/cli/parser.h"
#include "aether/engine/engine_base.h"
#include "aether/engine/ifstream_engine.h"
#include "aether/engine/fread_engine.h"
#include "aether/engine/pread_engine.h"
#include "aether/engine/io_uring_engine.h"

#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

namespace aether::benchmark {

BenchmarkResult BenchmarkRunner::run_single(
    engine::Engine& engine,
    size_t block_size,
    size_t queue_depth)
{
    std::cout << "  Running " << engine.name() << " ... "
              << std::flush;

    auto start = std::chrono::steady_clock::now();
    auto results = engine.read_sequential(block_size, queue_depth);
    auto end = std::chrono::steady_clock::now();

    auto wall_time = std::chrono::duration_cast<
        std::chrono::microseconds>(end - start);

    auto stats = Statistics::compute(
        engine.name(), results, block_size, queue_depth, wall_time);

    std::cout << stats.throughput_mbps << " MB/s, "
              << stats.avg_latency_us << " us avg, "
              << stats.p99_latency_us << " us p99"
              << std::endl;

    return stats;
}

std::vector<BenchmarkResult> BenchmarkRunner::run_all(
    const cli::Config& config)
{
    std::vector<BenchmarkResult> results;

    auto try_run = [&](std::unique_ptr<engine::Engine> eng) {
        try {
            eng->open(config.file_path);
            auto r = run_single(*eng, config.block_size,
                                config.queue_depth);
            eng->close();
            results.push_back(std::move(r));
        } catch (const std::exception& e) {
            std::cerr << "  " << eng->name()
                      << " failed: " << e.what() << std::endl;
        }
    };

    bool all = config.run_all_engines;
    const auto& selected = config.engines;

    auto should_run = [&](std::string_view name) {
        return all || std::find(selected.begin(), selected.end(),
                                name) != selected.end();
    };

    if (should_run("ifstream")) {
        try_run(std::make_unique<engine::IfstreamEngine>());
    }
    if (should_run("fread")) {
        try_run(std::make_unique<engine::FreadEngine>());
    }
    if (should_run("pread")) {
        try_run(std::make_unique<engine::PreadEngine>());
    }
    if (should_run("io_uring")) {
        try_run(std::make_unique<engine::IoUringEngine>(
            config.queue_depth));
    }

    return results;
}

} // namespace aether::benchmark
