#include "aether/engine/ifstream_engine.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <vector>

namespace aether::engine {

IfstreamEngine::~IfstreamEngine() {
    close();
}

std::string_view IfstreamEngine::name() const noexcept {
    return "ifstream";
}

void IfstreamEngine::open(const std::string& path) {
    close();
    stream_.open(path, std::ios::binary);
    if (!stream_) {
        throw std::runtime_error("ifstream: failed to open " + path);
    }
    file_size_ = std::filesystem::file_size(path);
}

void IfstreamEngine::close() {
    if (stream_.is_open()) {
        stream_.close();
    }
    file_size_ = 0;
}

size_t IfstreamEngine::file_size() const {
    return file_size_;
}

std::vector<ReadResult> IfstreamEngine::read_sequential(
    size_t block_size, size_t /*queue_depth*/)
{
    if (block_size == 0) {
        throw std::invalid_argument("block_size must be > 0");
    }

    std::vector<ReadResult> results;
    std::vector<char> buffer(block_size);
    size_t remaining = file_size_;

    while (remaining > 0) {
        size_t to_read = std::min(block_size, remaining);

        auto submit_time = std::chrono::steady_clock::now();
        stream_.read(buffer.data(), static_cast<std::streamsize>(to_read));
        auto completion_time = std::chrono::steady_clock::now();

        auto latency = completion_time - submit_time;
        auto bytes_read = static_cast<size_t>(stream_.gcount());

        results.push_back(ReadResult{
            .latency = latency,
            .bytes_read = bytes_read,
            .success = static_cast<bool>(stream_)
        });

        remaining -= bytes_read;
        if (bytes_read == 0) break;
    }

    return results;
}

} // namespace aether::engine
