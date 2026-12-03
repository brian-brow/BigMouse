add_library(shake_core STATIC
    src/detector.cpp
    src/animator.cpp
)

# PUBLIC: anything linking shake_core can #include <shake/...>.
target_include_directories(shake_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Required: this static lib gets linked into shake_cursor.so.
set_target_properties(shake_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_compile_options(shake_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
# Linked into the plugin .so: unique symbols would make it impossible to unload (see plugin/CMakeLists.txt).
target_compile_options(shake_core PRIVATE $<$<CXX_COMPILER_ID:GNU>:-fno-gnu-unique>)
