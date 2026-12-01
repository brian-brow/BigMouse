#pragma once

#include <memory>

#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopTimer.hpp>

#include <shake/detector.hpp>
#include <shake/animator.hpp>

inline HANDLE PHANDLE = nullptr;

inline std::unique_ptr<shake::Detector> g_detector;
inline std::unique_ptr<shake::Animator> g_animator;
