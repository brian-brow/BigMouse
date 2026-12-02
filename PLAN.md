# shake-cursor — Plan

A Hyprland plugin (C++23) that enlarges the cursor when you shake the mouse, like macOS "shake to locate".

Goal: get it **working** first, then refine how it feels.

## Decisions

| Question | Decision | Why |
|---|---|---|
| Language / form | C++ Hyprland plugin | Only the compositor can scale the cursor smoothly; plugins are C++-only in practice |
| `Sample` contents | Absolute positions `{x, y, t_ms}` | Matches what Hyprland's `mouseMove` event provides; detector derives deltas itself |
| Detector output | Binary for now, built continuous-ready | Get it working first; upgrade later without interface changes (see below) |
| Animation | Critically damped spring | No overshoot, handles mid-animation target changes, one stiffness knob |
| Time | Passed in, never read inside `core/` | Deterministic tests |
| Sampling | Plugin polls cursor position on a fixed timer (~120Hz), not per mouse event | Samples keep arriving when the mouse is still, so the shake decays naturally; evenly spaced data |
| Idle / Polling | Timer only runs in POLLING; IDLE has no timer at all | A permanent 120Hz timer keeps a laptop CPU out of deep C-states while the mouse is still (most of the time) |
| Two clocks | Poll timer drives the detector; rendered frames drive the animator | Detection timing is invisible; animation must be synced to the display to look smooth |

## Layout

```
shake-cursor/
├── CMakeLists.txt              # C++23, compile_commands, options SHAKE_BUILD_TESTS (ON) / SHAKE_BUILD_PLUGIN (OFF until M3)
├── core/                       # pure C++, std only, NO Hyprland
│   ├── CMakeLists.txt          # static lib shake_core, POSITION_INDEPENDENT_CODE ON
│   ├── include/shake/
│   │   ├── config.hpp
│   │   ├── detector.hpp
│   │   └── animator.hpp
│   └── src/
│       ├── detector.cpp
│       └── animator.cpp
├── tests/
│   ├── CMakeLists.txt          # doctest via FetchContent → core_tests
│   ├── main.cpp                # doctest main (2 lines, done)
│   ├── synth.hpp               # fake movement generators
│   ├── detector_test.cpp
│   └── animator_test.cpp
└── plugin/                     # ONLY place that includes Hyprland headers
    ├── CMakeLists.txt          # shake_cursor.so, links shake_core + pkg-config hyprland
    └── src/
        ├── main.cpp            # PLUGIN_API_VERSION / PLUGIN_INIT / PLUGIN_EXIT
        ├── state.hpp           # single global struct: detector, animator, hook handles
        ├── input.cpp/.hpp      # IDLE/POLLING state machine; poll timer (~120Hz): cursor pos → Sample → detector → animator target
        └── render.cpp/.hpp     # cursor draw hook: step animator, draw scaled, damage
```

Rule: if `core/` ever includes a Hyprland header, the test build should break. That's intended.

## Interfaces (sketch; finalize while writing)

```cpp
// config.hpp: every tunable number lives here
struct Config {
    double window_ms;        // detector looks this far back
    int    min_reversals;    // direction flips needed to count as a shake
    double min_speed;        // px/s; slower movement doesn't count
    double min_travel_px;    // ignore jitter: min distance between reversals
    double hold_ms;          // stay "shaking" this long after the last qualifying reversal
    double max_scale;        // e.g. 4.0
    double spring_stiffness; // higher = snappier
};

// detector.hpp
struct Sample { double x, y, t_ms; };

class Detector {
public:
    explicit Detector(const Config&);
    void   push(Sample);
    double target_scale() const;   // == 1 + intensity * (max_scale - 1)
private:
    double intensity_ = 0.0;       // in [0, 1]; binary for now: only 0 or 1
    // sliding window of samples, last-reversal time, ...
};

// animator.hpp
class Animator {
public:
    explicit Animator(const Config&);
    void   set_target(double scale);
    double step(double now_ms);    // advance to now, return current scale
    bool   settled() const;        // close enough to target, velocity ~0
};
```

**Continuous-ready:** everything outside the detector only ever sees `target_scale()` as a `double`. Going continuous later means changing only how `intensity_` is computed (e.g. from reversal count or speed), with no interface changes anywhere.

## Algorithm notes

**Detector (v1)**
1. Push the sample; drop samples older than `now - window_ms`.
2. Walk consecutive pairs; per axis (x and y separately), track direction sign.
3. A *reversal* = sign flip where the segment speed ≥ `min_speed` and travel since the last reversal ≥ `min_travel_px`.
4. Reversals in the window ≥ `min_reversals` → `intensity_ = 1`, remember `last_shake_t`.
5. Hysteresis: return to `intensity_ = 0` only once `now - last_shake_t > hold_ms`.
   - Decay works because the plugin polls at a fixed rate: a still mouse still produces samples.
6. Stay **rate-agnostic**: use each sample's `t_ms` for speeds and windows; never assume a fixed spacing.
   The poll rate is a plugin knob, not a detector assumption. (Rule of thumb: ≥ 60Hz or reversals get missed.)

**Input state machine (plugin/input.cpp)**

```
           mouseMove event
  ┌──────┐ ───────────────► ┌─────────┐
  │ IDLE │                  │ POLLING │  timer at ~120Hz, feeding the detector
  └──────┘ ◄─────────────── └─────────┘
           cursor still for idle_after_ms
           AND intensity == 0 (target_scale() == 1)
```
- IDLE: no timer registered. The `mouseMove` callback's only job is IDLE → POLLING (arm the timer). It does not push samples.
- POLLING: each tick reads the cursor position and pushes a `Sample`. Tracks the time of the last position change.
- POLLING → IDLE requires **both** conditions; requiring intensity == 0 means a shake followed by a dead stop keeps
  polling until the shake has decayed.
- `idle_after_ms` (e.g. 500ms) goes in the plugin, not in `core/Config`; the detector never knows about the timer.
- The detector keeps stale samples across IDLE; its time window must drop them (see the long-gap test in M1).

**Animator**
- Critically damped spring: `a = k·(target − x) − 2·√k·v`.
- Frame-rate independence matters: clamp `dt` (e.g. ≤ 50ms) so a stall doesn't cause a jump. Or use the closed-form critically damped solution, which is exact for any `dt` (worth learning).
- `settled()` when `|target − x|` and `|v|` are both below small epsilons; snap to the target when settled.

## Milestones

### M1: Build skeleton + Detector
- [x] Top-level `CMakeLists.txt` (C++23, `CMAKE_EXPORT_COMPILE_COMMANDS`, `SHAKE_BUILD_PLUGIN` option)
- [x] `core/` lib builds; `tests/` builds with doctest
- [x] `plugin/CMakeLists.txt` verified against Hyprland 0.56.2 headers (with throwaway stubs)
- [x] `synth.hpp`: `shake(...)`, `swipe(...)`, `still(...)`, `wiggle(...)`
- [x] Detector tests:
  - [x] fast shake → target > 1
  - [x] single fast swipe → 1 (fast, no reversals)
  - [x] slow wiggle → 1 (reversals, too slow)
  - [x] tiny jitter → 1 (below `min_travel_px`)
  - [x] stationary → 1
  - [x] shake then stop → stays big for `hold_ms`, then 1
  - [x] vertical shake also detected
  - [x] same shake sampled at 60Hz and 144Hz → both detected (rate-agnostic)
  - [x] slightly jittered timestamps don't break detection
  - [x] long gap (e.g. 10s) between samples doesn't count as a fast movement or a reversal (stale samples from before IDLE)

Loop: `mise run watch` (reruns tests on save), or `mise run test`. Filter: `mise run test -tc='*swipe*'`

### M2: Animator
- [ ] Reaches target and reports `settled()`
- [ ] Never overshoots (critically damped)
- [ ] Target change mid-animation is continuous (no jump in value)
- [ ] Same end result whether stepped at 60Hz or 144Hz (frame-rate independence)
- [ ] Huge `dt` (stall) doesn't explode

### M3: Plugin wiring (no rendering)
- [x] Find Hyprland headers matching the running version (0.56.2); `pkg-config --cflags hyprland`
- [x] Create `plugin/src/{main,input,render}.cpp`, then `mise run plugin`
- [x] `main.cpp` loads/unloads cleanly in a **nested** Hyprland session
- [x] `input.cpp`: Hyprland event-loop timer at ~120Hz → read cursor position → `Sample` (steady_clock ms) → detector
- [x] Timer is removed in `PLUGIN_EXIT` (a dangling timer firing into unloaded code = compositor crash)
- [x] IDLE/POLLING state machine (start by always polling, then add IDLE once detection works)
- [x] Verify with `powertop` (`sudo pacman -S powertop`): with the mouse still, Hyprland's wakeups/s match no-plugin baseline
- [x] Log state transitions (IDLE ↔ POLLING) while developing
- [x] Log "shake start / shake end" to the Hyprland log; tune `Config` against real input

### M4: Rendering (the hard part)

Design: software cursor **only while enlarged**. Hardware path is never touched
(hypr-dynamic-cursors does the same for shake-to-find: the plane is too small for a magnified cursor).

```
on_poll:  always → animator.set_target(detector.target_scale())   (resets the clock if retargeting from settled)
          target > 1 && !s_locked → lockSoftwareAll(), s_locked = true
          s_locked && settled && value == 1 → unlockSoftwareAll(), s_locked = false, damage_enlarged() (erase SW leftover)
          stop polling only when !shaking && idle && !s_locked
render hook (runs every rendered frame, HW or SW; the HW early-return is inside the original):
          scale = animator.step(now) → scale > 1 && !screencopy ? draw scaled around hotspot : original
          !settled → damage_enlarged() (keep frames coming)
damageIfSoftware hook: original, then damage_enlarged() while enlarged (Hyprland calls it before AND after each move)
damage_enlarged(): box at max(animator.value(), target) → g_pHyprRenderer->damageBox (public)
```

- [x] Study how `hypr-dynamic-cursors` hooks cursor rendering and handles software cursors
- [x] Hook `renderSoftwareCursorsFor` (0.56.2 signature has **no** `CRenderContext&`; dynamic-cursors' main targets newer Hyprland)
- [x] First: hook that only calls the original + `lockSoftwareAll()` in init → cursor looks unchanged (proves hook + address + software path)
- [x] Decide private-member access and function lookup: **no `#define private public` needed** (0.56.2 has public getters: `hotspot()`, `cursorSizeLogical()`, `currentCursorImage()`, `getCurrentCursorTexture()`); `findFunctionsByName` + demangled filter (`find_function` helper)
- [x] Draw at `animator.step(now)` scale, around the **hotspot** so the tip doesn't move
- [x] Hook `damageIfSoftware` to damage the **enlarged** box (otherwise trails)
- [x] Lock on shake start; unlock only when settled back at exactly 1. Both live in `on_poll` (not the render hook: unlocking re-renders the HW cursor, so keep it out of a frame); polling continues while locked
- [x] Damage the 1× box after unlocking: Hyprland 0.56.2 only clears the SW leftover when the cursor *leaves* a monitor (`updateCursorBackend`, c4cfe0e83)
- [x] `s_locked` guard: exactly one lock, exactly one unlock (Hyprland's lock is a counter shared with others)
- [x] Stale animator clock (snap instead of slide after a dead stop): `set_target` resets the clock when retargeting from settled, so only the frame clock ever steps
- [x] `PLUGIN_EXIT`: unhook everything, unlock (currently unconditional; becomes `if (s_locked)`)
- [x] Test in the **real** session: works (better than nested; nested sometimes stalled while shrinking)
- [x] Re-test in the real session once locking is dynamic: the HW↔SW switch itself is still untested (lock is permanent for now)
- [x] Remove debug toasts ("render hook called")

### M5: Polish (later)
- [ ] Continuous intensity
- [x] Config via Hyprland's config (`addConfigValueV2`, `plugin:shake_cursor:*`; in Lua: `hl.config({ plugin = { shake_cursor = { ... } } })`). Live reload rebuilds detector + animator; no `reloadConfig()` needed after load
- [ ] Higher-res cursor image when enlarged (avoid blurry upscaling)
- [ ] `hyprpm` packaging

## Risks / unknowns
- **Rendering hook API**: Hyprland internals change every release; M4 is where breakage happens.
- **Hardware cursor plane size**: the reason for forcing software cursors; verify on this GPU.
- **ABI**: the `.so` must be built against the exact running Hyprland version, or it won't load (or crashes). Always test in a nested session first.
  System headers currently match (`pkg-config --modversion hyprland` = 0.56.2). After every Hyprland update: rebuild.
- **Units / HiDPI**: positions are in Hyprland's logical (layout) coordinates, so `min_speed` / `min_travel_px` are
  logical px. Monitors with different scales may make shakes feel different; fine for v1.
- **Pointer lock** (games, some apps): cursor position stops changing, so no shake is detected. That's the desired behavior.
- **Cursor image quality**: scaling a 24px cursor 4× will look blurry; acceptable for v1.
