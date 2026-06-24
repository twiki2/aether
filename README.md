# Aether

A production-quality C++20 benchmark for Linux `io_uring` vs. traditional file I/O methods.

## Build

**Requirements:**
- CMake ≥ 3.20
- C++20 compiler (GCC 11+, Clang 14+)
- [liburing](https://github.com/axboe/liburing) (`liburing-dev` on Debian/Ubuntu, `liburing-devel` on Fedora)

```bash
# Install liburing (Debian/Ubuntu)
sudo apt install liburing-dev

# Build
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# (Optional) Run tests
cd build && ctest --output-on-failure
```

## Usage

First, generate a test file:

```bash
./build/tools/generate_test_file /tmp/test.bin 1024
```

Then run the benchmark:

```bash
# Run all engines (default)
./build/aether-bench --file /tmp/test.bin

# Run specific engines
./build/aether-bench --file /tmp/test.bin --engine io_uring --engine pread

# Custom parameters
./build/aether-bench \
    --file /tmp/test.bin \
    --queue-depth 128 \
    --block-size 65536 \
    --output /tmp/results
```

### Command-line options

| Option | Default | Description |
|--------|---------|-------------|
| `-f, --file <path>` | (required) | File to read |
| `-q, --queue-depth <n>` | 64 | io_uring queue depth |
| `-b, --block-size <n>` | 4096 | Read block size (bytes) |
| `-e, --engine <name>` | all | Engine: `ifstream`, `fread`, `pread`, `io_uring` |
| `-o, --output <dir>` | `.` | Output directory |
| `-h, --help` | | Show help |
| `-v, --version` | | Show version |

## Example output

```
SSD (HS-SSD-C100 SATA SSD)
Block Size: 65536
Queue Depth: 64

ifstream : 593 MB/s
fread    : 578 MB/s
pread    : 663 MB/s
io_uring : 1085 MB/s

```

## Project structure

```
├── CMakeLists.txt
├── include/aether/
│   ├── engine/            # I/O engine abstractions
│   │   ├── engine_base.h
│   │   ├── ifstream_engine.h
│   │   ├── fread_engine.h
│   │   ├── pread_engine.h
│   │   └── io_uring_engine.h
│   ├── benchmark/         # Benchmark runner & statistics
│   │   ├── benchmark_runner.h
│   │   └── statistics.h
│   ├── report/            # JSON & CSV output
│   │   ├── json_reporter.h
│   │   └── csv_reporter.h
│   └── cli/               # CLI argument parsing
│       └── parser.h
├── src/
│   ├── main.cpp
│   └── aether/…           # Corresponding implementations
├── tests/                 # GTest unit tests
└── tools/                 # Test file generator
```

## Engine reference

| Engine | API | Sync/Async | Notes |
|--------|-----|-----------|-------|
| `ifstream` | `std::ifstream::read` | Sync | C++ iostreams |
| `fread` | `std::fread` | Sync | C stdio |
| `pread` | `::pread` | Sync | Direct syscall, no seeking |
| `io_uring` | `io_uring` (liburing) | Async | Configurable queue depth, pipelined |

## Metrics

- **Throughput** – MiB/s (wall clock)
- **Average latency** – Mean per-block latency
- **p50/p95/p99 latency** – Percentile latencies (linear interpolation)

## Roadmap

- `O_DIRECT` support (bypass page cache)
- Registered buffers (fixed buffers)
- Lock-free submission/completion queues
- Predictive prefetching
- POSIX `aio` comparison
- Multi-file / directory traversal benchmarks
- Per-task profiling (perf_event_open)

## License

MIT
