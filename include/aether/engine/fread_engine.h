#pragma once

#include "aether/engine/engine_base.h"

#include <cstddef>
#include <cstdio>
#include <string>

namespace aether::engine {

class FreadEngine final : public Engine {
public:
    ~FreadEngine() override;

    std::string_view name() const noexcept override;
    void open(const std::string& path) override;
    void close() override;
    size_t file_size() const override;
    std::vector<ReadResult> read_sequential(
        size_t block_size, size_t queue_depth) override;

private:
    std::FILE* file_{nullptr};
    size_t file_size_{0};
};

} // namespace aether::engine
