#include <gtest/gtest.h>

#include "aether/cli/parser.h"

#include <string>
#include <vector>

namespace ac = aether::cli;

TEST(CliParserTest, DefaultValues) {
    const char* argv[] = {"aether-bench", "--file", "test.bin"};
    auto config = ac::parse(3, const_cast<char**>(argv));

    EXPECT_EQ(config.file_path, "test.bin");
    EXPECT_EQ(config.queue_depth, 64);
    EXPECT_EQ(config.block_size, 4096);
    EXPECT_EQ(config.output_dir, ".");
    EXPECT_TRUE(config.run_all_engines);
    EXPECT_TRUE(config.engines.empty());
}

TEST(CliParserTest, CustomValues) {
    const char* argv[] = {
        "aether-bench",
        "--file", "data.bin",
        "--queue-depth", "128",
        "--block-size", "65536",
        "--output", "/tmp/results"
    };
    auto config = ac::parse(9, const_cast<char**>(argv));

    EXPECT_EQ(config.file_path, "data.bin");
    EXPECT_EQ(config.queue_depth, 128);
    EXPECT_EQ(config.block_size, 65536);
    EXPECT_EQ(config.output_dir, "/tmp/results");
    EXPECT_TRUE(config.run_all_engines);
}

TEST(CliParserTest, ShortOptions) {
    const char* argv[] = {
        "bench",
        "-f", "foo.bin",
        "-q", "32",
        "-b", "1024"
    };
    auto config = ac::parse(7, const_cast<char**>(argv));

    EXPECT_EQ(config.file_path, "foo.bin");
    EXPECT_EQ(config.queue_depth, 32);
    EXPECT_EQ(config.block_size, 1024);
}

TEST(CliParserTest, SelectSingleEngine) {
    const char* argv[] = {
        "bench", "--file", "x.bin",
        "--engine", "io_uring"
    };
    auto config = ac::parse(5, const_cast<char**>(argv));

    EXPECT_FALSE(config.run_all_engines);
    ASSERT_EQ(config.engines.size(), 1);
    EXPECT_EQ(config.engines[0], "io_uring");
}

TEST(CliParserTest, SelectMultipleEngines) {
    const char* argv[] = {
        "bench", "--file", "x.bin",
        "--engine", "pread",
        "--engine", "io_uring"
    };
    auto config = ac::parse(7, const_cast<char**>(argv));

    EXPECT_FALSE(config.run_all_engines);
    ASSERT_EQ(config.engines.size(), 2);
    EXPECT_EQ(config.engines[0], "pread");
    EXPECT_EQ(config.engines[1], "io_uring");
}

TEST(CliParserTest, ShowHelp) {
    const char* argv[] = {"bench", "--help"};
    auto config = ac::parse(2, const_cast<char**>(argv));
    EXPECT_TRUE(config.show_help);
}

TEST(CliParserTest, MissingFileIsError) {
    const char* argv[] = {"bench", "--queue-depth", "10"};
    auto config = ac::parse(3, const_cast<char**>(argv));
    EXPECT_TRUE(config.file_path.empty());
}

TEST(CliParserTest, UnknownArgumentThrows) {
    const char* argv[] = {"bench", "--file", "x.bin", "--unknown"};
    EXPECT_THROW(
        ac::parse(4, const_cast<char**>(argv)),
        std::invalid_argument);
}
