#pragma once

#include "aether/engine/engine_base.h"

#include <string>

namespace aether::engine {

class PreadEngine final : public Engine {
public:
    ~PreadEngine() override;

    std::string_view name() const noexcept override;
    void open(const std::string& path) override;
    void close() override;
    size_t file_size() const override;
    std::vector<ReadResult> read_sequential(
        size_t block_size, size_t queue_depth) override;

private:
    int fd_{-1};
    size_t file_size_{0};
};

} // namespace aether::engine
