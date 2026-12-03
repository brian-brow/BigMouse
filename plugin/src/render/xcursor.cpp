#include "render/xcursor.hpp"

#include <cstdlib>

#include <X11/Xcursor/Xcursor.h>

std::optional<CursorPixels> load_xcursor(const std::string& shape, int size) {
    const char* env   = std::getenv("XCURSOR_THEME");
    const char* theme = env ? env : "default";

    XcursorImage* img = XcursorLibraryLoadImage(shape.c_str(), theme, size);
    if (!img)
        return std::nullopt;

    CursorPixels out{
        .width  = static_cast<int>(img->width),
        .height = static_cast<int>(img->height),
        .xhot   = static_cast<int>(img->xhot),
        .yhot   = static_cast<int>(img->yhot),
        .pixels = std::vector<uint32_t>(img->pixels, img->pixels + img->width * img->height),
    };

    XcursorImageDestroy(img);
    return out;
}
