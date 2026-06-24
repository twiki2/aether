#include "aether/engine/io_uring_engine.h"

#include <algorithm>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <queue>
#include <stdexcept>
#include <system_error>

#include <fcntl.h>
#include <liburing.h>
#include <sys/stat.h>
#include <unistd.h>

namespace aether::engine {

struct IoUringEngine::Impl {
    static constexpr unsigned RING_MULTIPLIER = 2;

    int fd_{-1};
    size_t file_size_{0};
    size_t queue_depth_{0};
    struct io_uring ring_{};
    bool ring_initialized_{false};

    struct ReadSlot {
        std::vector<char> buffer;
        std::chrono::steady_clock::time_point submit_time;
    };

    explicit Impl(size_t queue_depth) : queue_depth_(queue_depth) {}

    ~Impl() {
        close();
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;
    Impl(Impl&&) = delete;
    Impl& operator=(Impl&&) = delete;

    void open(const std::string& path) {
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
            throw std::system_error(saved_errno, std::generic_category(),
                                    "fstat");
        }
        file_size_ = static_cast<size_t>(st.st_size);

        int ret = io_uring_queue_init(
            static_cast<unsigned>(queue_depth_ * RING_MULTIPLIER),
            &ring_, 0);
        if (ret < 0) {
            ::close(fd_);
            fd_ = -1;
            throw std::system_error(-ret, std::generic_category(),
                                    "io_uring_queue_init");
        }
        ring_initialized_ = true;
    }

    void close() {
        if (ring_initialized_) {
            io_uring_queue_exit(&ring_);
            ring_initialized_ = false;
        }
        if (fd_ >= 0) {
            ::close(fd_);
            fd_ = -1;
        }
        file_size_ = 0;
    }

    std::vector<ReadResult> read_sequential(
        size_t block_size, size_t /*queue_depth_param*/)
    {
        if (block_size == 0) {
            throw std::invalid_argument("block_size must be > 0");
        }
        if (file_size_ == 0) {
            return {};
        }

        size_t total_blocks = (file_size_ + block_size - 1) / block_size;
        size_t qd = std::min(queue_depth_, total_blocks);
        if (qd == 0) qd = 1;

        std::vector<ReadSlot> slots(qd);
        for (auto& s : slots) {
            s.buffer.resize(block_size);
        }

        std::queue<size_t> free_slots;
        for (size_t i = 0; i < qd; ++i) {
            free_slots.push(i);
        }

        std::vector<ReadResult> results;
        results.reserve(total_blocks);

        size_t submitted = 0;
        size_t completed = 0;

        auto submit_next = [&]() -> bool {
            if (submitted >= total_blocks) return false;
            if (free_slots.empty()) return false;

            size_t slot_idx = free_slots.front();
            free_slots.pop();

            off_t offset = static_cast<off_t>(submitted) *
                           static_cast<off_t>(block_size);
            size_t to_read = std::min(
                block_size,
                file_size_ - static_cast<size_t>(offset));

            auto* sqe = io_uring_get_sqe(&ring_);
            if (!sqe) {
                throw std::runtime_error("io_uring_get_sqe: no free entries");
            }

            io_uring_prep_read(sqe, fd_,
                               slots[slot_idx].buffer.data(),
                               to_read, offset);
            slots[slot_idx].submit_time =
                std::chrono::steady_clock::now();
            io_uring_sqe_set_data(sqe, &slots[slot_idx]);

            ++submitted;
            return true;
        };

        // Submit initial batch
        for (size_t i = 0; i < qd; ++i) {
            submit_next();
        }

        int ret = io_uring_submit(&ring_);
        if (ret < 0) {
            throw std::system_error(
                -ret, std::generic_category(),
                "io_uring_submit (initial)");
        }

        // Pipeline
        while (completed < total_blocks) {
            io_uring_cqe* cqe = nullptr;
            ret = io_uring_wait_cqe(&ring_, &cqe);
            if (ret < 0) {
                throw std::system_error(
                    -ret, std::generic_category(),
                    "io_uring_wait_cqe");
            }

            auto* slot = static_cast<ReadSlot*>(
                io_uring_cqe_get_data(cqe));
            auto now = std::chrono::steady_clock::now();
            auto latency = now - slot->submit_time;

            results.push_back(ReadResult{
                .latency = latency,
                .bytes_read = static_cast<size_t>(
                    static_cast<size_t>(std::max(0, cqe->res))),
                .success = cqe->res >= 0
            });

            io_uring_cqe_seen(&ring_, cqe);
            ++completed;

            size_t slot_idx = static_cast<size_t>(
                slot - slots.data());
            free_slots.push(slot_idx);

            // Submit next if more work
            if (submitted < total_blocks) {
                submit_next();
                ret = io_uring_submit(&ring_);
                if (ret < 0) {
                    throw std::system_error(
                        -ret, std::generic_category(),
                        "io_uring_submit (pipeline)");
                }
            }
        }

        return results;
    }

    int submit() {
        int ret = io_uring_submit(&ring_);
        if (ret < 0) {
            throw std::system_error(-ret, std::generic_category(),
                                    "io_uring_submit");
        }
        return ret;
    }

    int submit_and_wait(unsigned wait_nr) {
        int ret = io_uring_submit_and_wait(&ring_, wait_nr);
        if (ret < 0) {
            throw std::system_error(-ret, std::generic_category(),
                                    "io_uring_submit_and_wait");
        }
        return ret;
    }

    ReadResult get_completion() {
        io_uring_cqe* cqe = nullptr;
        int ret = io_uring_wait_cqe(&ring_, &cqe);
        if (ret < 0) {
            throw std::system_error(-ret, std::generic_category(),
                                    "io_uring_wait_cqe");
        }

        auto* slot = static_cast<ReadSlot*>(
            io_uring_cqe_get_data(cqe));
        auto now = std::chrono::steady_clock::now();
        auto latency = now - slot->submit_time;

        ReadResult result{
            .latency = latency,
            .bytes_read = static_cast<size_t>(
                static_cast<size_t>(std::max(0, cqe->res))),
            .success = cqe->res >= 0
        };

        io_uring_cqe_seen(&ring_, cqe);
        return result;
    }
};

IoUringEngine::IoUringEngine(size_t queue_depth)
    : impl_(std::make_unique<Impl>(queue_depth)) {}

IoUringEngine::~IoUringEngine() = default;

IoUringEngine::IoUringEngine(IoUringEngine&&) noexcept = default;
IoUringEngine& IoUringEngine::operator=(IoUringEngine&&) noexcept = default;

std::string_view IoUringEngine::name() const noexcept {
    return "io_uring";
}

void IoUringEngine::open(const std::string& path) {
    impl_->open(path);
}

void IoUringEngine::close() {
    impl_->close();
}

size_t IoUringEngine::file_size() const {
    return impl_->file_size_;
}

std::vector<ReadResult> IoUringEngine::read_sequential(
    size_t block_size, size_t queue_depth)
{
    return impl_->read_sequential(block_size, queue_depth);
}

int IoUringEngine::submit() {
    return impl_->submit();
}

int IoUringEngine::submit_and_wait(unsigned wait_nr) {
    return impl_->submit_and_wait(wait_nr);
}

ReadResult IoUringEngine::get_completion() {
    return impl_->get_completion();
}

} // namespace aether::engine
