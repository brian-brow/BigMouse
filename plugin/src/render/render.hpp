#pragma once

#include <string>

void damage_enlarged();

void* find_function(const std::string& search, const std::string& demangled);

void render_init();
void render_shutdown();
