#include <gtest/gtest.h>

#include "aether/engine/io_uring_engine.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <numeric>
#include <string>
#include <vector>

#include <fcntl.h>
#include <unistd.h>

namespace ae = aether::engine;

class IoUringEngineTest : public ::testing::Test {
protected:
    std::string test_file_;
    static constexpr size_t TEST_FILE_SIZE = 1024 * 1024; // 1 MiB
    static constexpr size_t QUEUE_DEPTH = 16;

    static std::string create_temp_file() {
        char pattern[] = "/tmp/aether_test_XXXXXX";
        int fd = ::mkstemp(pattern);
        if (fd < 0) {
            throw std::runtime_error("mkstemp failed");
        }
        ::close(fd);
        return std::string(pattern);
    }

    void SetUp() override {
        test_file_ = create_temp_file();

        // Create a test file with known content
        std::vector<char> buf(4096);
        std::iota(buf.begin(), buf.end(), 0);

        int fd = ::open(test_file_.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        ASSERT_GE(fd, 0) << "Failed to open temp file: " << test_file_
                         << " (" << std::strerror(errno) << ")";

        size_t written = 0;
        while (written < TEST_FILE_SIZE) {
            size_t to_write = std::min(
                buf.size(), TEST_FILE_SIZE - written);
            ssize_t ret = ::write(fd, buf.data(), to_write);
            ASSERT_EQ(ret, static_cast<ssize_t>(to_write));
            written += static_cast<size_t>(ret);
        }

        ::close(fd);
    }

    void TearDown() override {
        std::filesystem::remove(test_file_);
    }
};

TEST_F(IoUringEngineTest, OpenAndClose) {
    ae::IoUringEngine engine(QUEUE_DEPTH);
    ASSERT_NO_THROW(engine.open(test_file_));
    EXPECT_EQ(engine.file_size(), TEST_FILE_SIZE);
    EXPECT_NO_THROW(engine.close());
}

TEST_F(IoUringEngineTest, ReadSequential) {
    ae::IoUringEngine engine(QUEUE_DEPTH);
    engine.open(test_file_);

    auto results = engine.read_sequential(4096, QUEUE_DEPTH);
    EXPECT_FALSE(results.empty());

    size_t total_bytes = 0;
    for (const auto& r : results) {
        EXPECT_TRUE(r.success);
        total_bytes += r.bytes_read;
    }
    EXPECT_EQ(total_bytes, TEST_FILE_SIZE);

    engine.close();
}

TEST_F(IoUringEngineTest, ReadWithDifferentBlockSize) {
    ae::IoUringEngine engine(QUEUE_DEPTH);
    engine.open(test_file_);

    auto results = engine.read_sequential(8192, QUEUE_DEPTH);
    EXPECT_FALSE(results.empty());

    size_t total = 0;
    for (const auto& r : results) {
        total += r.bytes_read;
    }
    EXPECT_EQ(total, TEST_FILE_SIZE);

    engine.close();
}

TEST_F(IoUringEngineTest, NoBlocksForEmptyFile) {
    std::string empty = create_temp_file();

    ae::IoUringEngine engine(QUEUE_DEPTH);
    engine.open(empty);
    auto results = engine.read_sequential(4096, QUEUE_DEPTH);
    EXPECT_TRUE(results.empty());
    engine.close();

    std::filesystem::remove(empty);
}

TEST_F(IoUringEngineTest, Movable) {
    ae::IoUringEngine engine1(QUEUE_DEPTH);
    engine1.open(test_file_);

    ae::IoUringEngine engine2(std::move(engine1));
    EXPECT_EQ(engine2.file_size(), TEST_FILE_SIZE);

    auto results = engine2.read_sequential(4096, QUEUE_DEPTH);
    EXPECT_FALSE(results.empty());

    engine2.close();
}

TEST_F(IoUringEngineTest, LatencyMeasurementsAreReasonable) {
    ae::IoUringEngine engine(QUEUE_DEPTH);
    engine.open(test_file_);

    auto results = engine.read_sequential(4096, QUEUE_DEPTH);
    ASSERT_FALSE(results.empty());

    for (const auto& r : results) {
        auto us = std::chrono::duration_cast<
            std::chrono::microseconds>(r.latency).count();
        // Latency should be positive and reasonable (< 1 second)
        EXPECT_GT(us, 0);
        EXPECT_LT(us, 1'000'000);
    }

    engine.close();
}
