add_executable(test_aether
    test_statistics.cpp
    test_cli.cpp
    test_io_uring_engine.cpp
)
target_link_libraries(test_aether
    PRIVATE
        aether
        GTest::gtest
        GTest::gtest_main
)
target_compile_definitions(test_aether PRIVATE AETHER_VERSION="${PROJECT_VERSION}")

add_test(NAME test_aether COMMAND test_aether)
