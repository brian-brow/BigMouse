#include "hooks.hpp"
#include "state.hpp"

#include <stdexcept>

void* find_function(const std::string& search, const std::string& demangled) {
    for (const auto& m : HyprlandAPI::findFunctionsByName(PHANDLE, search)) {
        if (m.demangled.contains(demangled))
            return m.address;
    }
    throw std::runtime_error("[Big Mouse] " + search + " not found");
}
