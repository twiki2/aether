#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace aether::cli {

struct Config {
    std::string file_path;
    size_t queue_depth{64};
    size_t block_size{4096};
    std::string output_dir{"."};
    std::vector<std::string> engines;
    bool run_all_engines{true};
    bool show_help{false};
};

Config parse(int argc, char* argv[]);
void print_usage(std::string_view program);
void print_version();

} // namespace aether::cli
