#pragma once

#include "aether/engine/engine_base.h"

#include <memory>
#include <string>

namespace aether::engine {

class IoUringEngine final : public Engine {
public:
    explicit IoUringEngine(size_t queue_depth = 64);
    ~IoUringEngine() override;

    IoUringEngine(const IoUringEngine&) = delete;
    IoUringEngine& operator=(const IoUringEngine&) = delete;
    IoUringEngine(IoUringEngine&&) noexcept;
    IoUringEngine& operator=(IoUringEngine&&) noexcept;

    std::string_view name() const noexcept override;
    void open(const std::string& path) override;
    void close() override;
    size_t file_size() const override;
    std::vector<ReadResult> read_sequential(
        size_t block_size, size_t queue_depth) override;

    int submit();
    int submit_and_wait(unsigned wait_nr);
    ReadResult get_completion();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace aether::engine
