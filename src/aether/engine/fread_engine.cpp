#include "aether/engine/fread_engine.h"

#include <algorithm>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace aether::engine {

FreadEngine::~FreadEngine() {
    close();
}

std::string_view FreadEngine::name() const noexcept {
    return "fread";
}

void FreadEngine::open(const std::string& path) {
    close();
    file_ = std::fopen(path.c_str(), "rb");
    if (!file_) {
        throw std::system_error(errno, std::generic_category(),
                                "fopen: " + path);
    }
    file_size_ = std::filesystem::file_size(path);
}

void FreadEngine::close() {
    if (file_) {
        std::fclose(file_);
        file_ = nullptr;
    }
    file_size_ = 0;
}

size_t FreadEngine::file_size() const {
    return file_size_;
}

std::vector<ReadResult> FreadEngine::read_sequential(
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
        size_t bytes_read = std::fread(buffer.data(), 1, to_read, file_);
        auto completion_time = std::chrono::steady_clock::now();

        auto latency = completion_time - submit_time;

        results.push_back(ReadResult{
            .latency = latency,
            .bytes_read = bytes_read,
            .success = bytes_read > 0 || std::feof(file_)
        });

        remaining -= bytes_read;
        if (bytes_read == 0) break;
    }

    return results;
}

} // namespace aether::engine
