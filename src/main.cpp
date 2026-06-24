#include "aether/benchmark/benchmark_runner.h"
#include "aether/cli/parser.h"
#include "aether/report/csv_reporter.h"
#include "aether/report/json_reporter.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char* argv[]) {
    try {
        auto config = aether::cli::parse(argc, argv);

        if (config.show_help) {
            aether::cli::print_usage(
                argc > 0 ? argv[0] : "aether-bench");
            return EXIT_SUCCESS;
        }

        if (config.file_path.empty()) {
            std::cerr << "Error: --file is required.\n";
            aether::cli::print_usage(
                argc > 0 ? argv[0] : "aether-bench");
            return EXIT_FAILURE;
        }

        if (!std::filesystem::exists(config.file_path)) {
            std::cerr << "Error: file not found: "
                      << config.file_path << std::endl;
            return EXIT_FAILURE;
        }

        auto file_size = std::filesystem::file_size(config.file_path);
        std::cout << "Aether I/O Benchmark\n"
                  << "  File:         " << config.file_path << "\n"
                  << "  Size:         " << file_size << " bytes ("
                  << (static_cast<double>(file_size) /
                      (1024.0 * 1024.0)) << " MiB)\n"
                  << "  Block size:   " << config.block_size << "\n"
                  << "  Queue depth:  " << config.queue_depth << "\n"
                  << std::endl;

        aether::benchmark::BenchmarkRunner runner;
        auto results = runner.run_all(config);

        if (results.empty()) {
            std::cout << "No benchmark results collected." << std::endl;
            return EXIT_SUCCESS;
        }

        auto json_path = config.output_dir + "/results.json";
        auto csv_path = config.output_dir + "/results.csv";

        aether::report::JsonReporter::save(results, json_path);
        aether::report::CsvReporter::save(results, csv_path);

        std::cout << "\nResults saved to:\n"
                  << "  " << json_path << "\n"
                  << "  " << csv_path << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
