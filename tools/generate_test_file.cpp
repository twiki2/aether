#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <system_error>
#include <vector>

#include <fcntl.h>
#include <unistd.h>

namespace {

size_t parse_size(const char* s) {
    char* end = nullptr;
    unsigned long long val = std::strtoull(s, &end, 10);
    if (*end != '\0') {
        throw std::invalid_argument(
            std::string("Invalid size: ") + s);
    }
    return static_cast<size_t>(val);
}

} // anonymous namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << (argc > 0 ? argv[0] : "generate_test_file")
                  << " <path> <size_mb>\n"
                  << "  Generate a test file of <size_mb> MiB filled with "
                     "a deterministic pattern.\n";
        return EXIT_FAILURE;
    }

    try {
        std::string path = argv[1];
        size_t size_mb = parse_size(argv[2]);
        size_t total_size = size_mb * 1024ULL * 1024ULL;

        int fd = ::open(path.c_str(),
                        O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            throw std::system_error(errno, std::generic_category(),
                                    "open: " + path);
        }

        constexpr size_t BUFFER_SIZE = 64 * 1024; // 64 KiB chunk
        std::vector<char> buffer(BUFFER_SIZE);
        std::iota(buffer.begin(), buffer.end(), 0);

        size_t written = 0;
        while (written < total_size) {
            size_t to_write = std::min(BUFFER_SIZE,
                                       total_size - written);
            ssize_t ret = ::write(fd, buffer.data(), to_write);
            if (ret < 0) {
                int err = errno;
                ::close(fd);
                throw std::system_error(err, std::generic_category(),
                                        "write");
            }
            if (ret == 0) {
                ::close(fd);
                throw std::runtime_error("write returned 0");
            }
            written += static_cast<size_t>(ret);
        }

        ::close(fd);

        std::cout << "Created " << path << ": "
                  << total_size << " bytes ("
                  << size_mb << " MiB)\n";

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
