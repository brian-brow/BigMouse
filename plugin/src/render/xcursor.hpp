#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct CursorPixels {
    int                   width  = 0;
    int                   height = 0;
    int                   xhot   = 0;
    int                   yhot   = 0;
    std::vector<uint32_t> pixels;
};

std::optional<CursorPixels> load_xcursor(const std::string& shape, int size);
