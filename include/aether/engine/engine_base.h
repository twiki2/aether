#pragma once

#include <chrono>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace aether::engine {

struct ReadResult {
    std::chrono::steady_clock::duration latency{};
    size_t bytes_read{0};
    bool success{false};
};

class Engine {
public:
    virtual ~Engine() = default;

    virtual std::string_view name() const = 0;
    virtual void open(const std::string& path) = 0;
    virtual void close() = 0;
    virtual size_t file_size() const = 0;

    virtual std::vector<ReadResult> read_sequential(
        size_t block_size, size_t queue_depth) = 0;
};

} // namespace aether::engine
