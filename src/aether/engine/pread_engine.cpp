#include "aether/engine/pread_engine.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <stdexcept>
#include <system_error>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <vector>

namespace aether::engine {

PreadEngine::~PreadEngine() {
    close();
}

std::string_view PreadEngine::name() const noexcept {
    return "pread";
}

void PreadEngine::open(const std::string& path) {
    close();
    fd_ = ::open(path.c_str(), O_RDONLY);
    if (fd_ < 0) {
        throw std::system_error(errno, std::generic_category(),
                                "open: " + path);
    }
    struct stat st;
    if (::fstat(fd_, &st) < 0) {
        int saved_errno = errno;
        ::close(fd_);
        fd_ = -1;
        throw std::system_error(saved_errno, std::generic_category(), "fstat");
    }
    file_size_ = static_cast<size_t>(st.st_size);
}

void PreadEngine::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
    file_size_ = 0;
}

size_t PreadEngine::file_size() const {
    return file_size_;
}

std::vector<ReadResult> PreadEngine::read_sequential(
    size_t block_size, size_t /*queue_depth*/)
{
    if (block_size == 0) {
        throw std::invalid_argument("block_size must be > 0");
    }

    std::vector<ReadResult> results;
    std::vector<char> buffer(block_size);
    off_t offset = 0;
    size_t remaining = file_size_;

    while (remaining > 0) {
        size_t to_read = std::min(block_size, remaining);

        auto submit_time = std::chrono::steady_clock::now();
        ssize_t bytes_read = ::pread(fd_, buffer.data(), to_read, offset);
        auto completion_time = std::chrono::steady_clock::now();

        auto latency = completion_time - submit_time;

        if (bytes_read < 0) {
            results.push_back(ReadResult{
                .latency = latency,
                .bytes_read = 0,
                .success = false
            });
            break;
        }

        results.push_back(ReadResult{
            .latency = latency,
            .bytes_read = static_cast<size_t>(bytes_read),
            .success = true
        });

        remaining -= static_cast<size_t>(bytes_read);
        offset += static_cast<off_t>(bytes_read);
        if (bytes_read == 0) break;
    }

    return results;
}

} // namespace aether::engine
