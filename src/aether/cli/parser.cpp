#include "aether/cli/parser.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace aether::cli {

namespace {

std::string_view shift(std::span<char*>& args) {
    if (args.empty()) {
        throw std::runtime_error("Unexpected end of arguments");
    }
    auto val = args[0];
    args = args.subspan(1);
    return val;
}

bool match(std::string_view arg, std::string_view short_form,
           std::string_view long_form) {
    return arg == short_form || arg == long_form;
}

size_t parse_size(std::string_view s) {
    size_t val = 0;
    for (char c : s) {
        if (c < '0' || c > '9') {
            throw std::invalid_argument(
                std::string("Invalid number: ") + std::string(s));
        }
        val = val * 10 + static_cast<size_t>(c - '0');
    }
    return val;
}

} // anonymous namespace

Config parse(int argc, char* argv[]) {
    Config config;

    auto args = std::span(argv, static_cast<size_t>(argc));

    if (args.empty()) {
        return config;
    }

    auto program = shift(args); // program name

    if (args.empty()) {
        return config;
    }

    while (!args.empty()) {
        auto arg = std::string_view(args[0]);

        if (match(arg, "-h", "--help")) {
            config.show_help = true;
            shift(args);
        } else if (match(arg, "-v", "--version")) {
            std::cout << "aether-bench v" << AETHER_VERSION << std::endl;
            std::exit(0);
        } else if (match(arg, "-f", "--file")) {
            shift(args);
            config.file_path = shift(args);
        } else if (match(arg, "-q", "--queue-depth")) {
            shift(args);
            config.queue_depth = parse_size(shift(args));
        } else if (match(arg, "-b", "--block-size")) {
            shift(args);
            config.block_size = parse_size(shift(args));
        } else if (match(arg, "-o", "--output")) {
            shift(args);
            config.output_dir = shift(args);
        } else if (match(arg, "-e", "--engine")) {
            shift(args);
            config.run_all_engines = false;
            config.engines.push_back(std::string(shift(args)));
        } else {
            throw std::invalid_argument(
                std::string("Unknown argument: ") + std::string(arg));
        }
    }

    return config;
}

void print_usage(std::string_view program) {
    std::cout
        << "Usage: " << program << " [options]\n"
        << "\n"
        << "Benchmark Linux file I/O methods.\n"
        << "\n"
        << "Required:\n"
        << "  -f, --file <path>        File to read\n"
        << "\n"
        << "Options:\n"
        << "  -q, --queue-depth <n>    io_uring queue depth (default: 64)\n"
        << "  -b, --block-size <n>     Read block size in bytes (default: 4096)\n"
        << "  -e, --engine <name>      Engine to run (ifstream|fread|pread|io_uring)\n"
        << "                           May be specified multiple times.\n"
        << "                           Default: run all engines.\n"
        << "  -o, --output <dir>       Output directory for results (default: .)\n"
        << "  -h, --help               Show this help message\n"
        << "  -v, --version            Show version\n"
        << "\n"
        << "Examples:\n"
        << "  " << program << " --file test.bin\n"
        << "  " << program << " --file test.bin --queue-depth 128 --block-size 65536\n"
        << "  " << program << " --file test.bin --engine io_uring --engine pread\n"
        << std::endl;
}

void print_version() {
    std::cout << "aether-bench v" << AETHER_VERSION << std::endl;
}

} // namespace aether::cli
