#include <gtest/gtest.h>

#include "aether/benchmark/statistics.h"
#include "aether/engine/engine_base.h"

#include <chrono>
#include <cstddef>
#include <vector>

namespace ae = aether::engine;
namespace ab = aether::benchmark;

TEST(StatisticsTest, EmptyResults) {
    std::vector<ae::ReadResult> empty;
    auto r = ab::Statistics::compute(
        "test", empty, 4096, 1, std::chrono::microseconds(0));

    EXPECT_EQ(r.engine_name, "test");
    EXPECT_EQ(r.block_size, 4096);
    EXPECT_EQ(r.total_ops, 0);
    EXPECT_EQ(r.total_bytes, 0);
    EXPECT_DOUBLE_EQ(r.throughput_mbps, 0.0);
    EXPECT_DOUBLE_EQ(r.avg_latency_us, 0.0);
    EXPECT_DOUBLE_EQ(r.p50_latency_us, 0.0);
}

TEST(StatisticsTest, SingleResult) {
    std::vector<ae::ReadResult> results = {
        {std::chrono::microseconds(500), 4096, true}
    };

    auto r = ab::Statistics::compute(
        "test", results, 4096, 1, std::chrono::microseconds(500));

    EXPECT_EQ(r.total_ops, 1);
    EXPECT_EQ(r.total_bytes, 4096);
    EXPECT_DOUBLE_EQ(r.avg_latency_us, 500.0);
    EXPECT_DOUBLE_EQ(r.p50_latency_us, 500.0);
    EXPECT_DOUBLE_EQ(r.p95_latency_us, 500.0);
    EXPECT_DOUBLE_EQ(r.p99_latency_us, 500.0);
}

TEST(StatisticsTest, KnownValues) {
    std::vector<ae::ReadResult> results;
    for (int i = 1; i <= 5; ++i) {
        results.push_back({
            std::chrono::microseconds(i * 100),
            4096, true
        });
    }

    auto r = ab::Statistics::compute(
        "test", results, 4096, 1, std::chrono::microseconds(1500));

    EXPECT_EQ(r.total_ops, 5);
    EXPECT_EQ(r.total_bytes, 5 * 4096);
    EXPECT_DOUBLE_EQ(r.avg_latency_us, 300.0);

    // p50: index = 0.5 * 4 = 2.0 -> sorted[2] = 300
    EXPECT_DOUBLE_EQ(r.p50_latency_us, 300.0);

    // p95: index = 0.95 * 4 = 3.8
    // sorted[3]=400, sorted[4]=500, frac=0.8
    // = 400 * 0.2 + 500 * 0.8 = 480
    EXPECT_DOUBLE_EQ(r.p95_latency_us, 480.0);

    // p99: index = 0.99 * 4 = 3.96
    // = 400 * 0.04 + 500 * 0.96 = 496
    EXPECT_DOUBLE_EQ(r.p99_latency_us, 496.0);

    double expected_mbps =
        (5.0 * 4096.0 / (1024.0 * 1024.0))
        / (1500.0 / 1'000'000.0);
    EXPECT_NEAR(r.throughput_mbps, expected_mbps, 0.001);
}

TEST(StatisticsTest, ThroughputComputation) {
    std::vector<ae::ReadResult> results;
    for (int i = 0; i < 100; ++i) {
        results.push_back({
            std::chrono::microseconds(100),
            4096, true
        });
    }

    auto r = ab::Statistics::compute(
        "test", results, 4096, 1, std::chrono::microseconds(1'000'000));

    EXPECT_EQ(r.total_bytes, 100 * 4096);
    double expected =
        (100.0 * 4096.0 / (1024.0 * 1024.0))
        / (1'000'000.0 / 1'000'000.0);
    EXPECT_NEAR(r.throughput_mbps, expected, 0.001);
}

TEST(StatisticsTest, PercentileEdgeCases) {
    std::vector<double> data = {1.0, 2.0, 3.0};

    EXPECT_DOUBLE_EQ(ab::Statistics::percentile(data, 0.0), 1.0);
    EXPECT_DOUBLE_EQ(ab::Statistics::percentile(data, 50.0), 2.0);
    EXPECT_DOUBLE_EQ(ab::Statistics::percentile(data, 100.0), 3.0);

    std::vector<double> single = {42.0};
    EXPECT_DOUBLE_EQ(ab::Statistics::percentile(single, 50.0), 42.0);

    std::vector<double> empty;
    EXPECT_DOUBLE_EQ(ab::Statistics::percentile(empty, 50.0), 0.0);
}
