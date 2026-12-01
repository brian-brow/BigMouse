include(FetchContent)

# doctest's own CMakeLists declares an ancient minimum version that CMake 4.x rejects.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.11
    GIT_SHALLOW    TRUE
    SYSTEM         # treat as a system header: no warnings from doctest's own code
)
FetchContent_MakeAvailable(doctest)

add_executable(core_tests
    main.cpp
    detector_test.cpp
    animator_test.cpp
)

target_link_libraries(core_tests PRIVATE shake_core doctest::doctest)
target_compile_options(core_tests PRIVATE -Wall -Wextra -Wpedantic)

# Lets `ctest --test-dir build` run it too.
add_test(NAME core_tests COMMAND core_tests)
