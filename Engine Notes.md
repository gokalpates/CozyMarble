# GCE — Engine TODO

## 1. Resources

- [ ] **1.1** Check return values when loading default resources.
    - Log any load errors.
    - Helps catch missing or corrupted resources.

## 2. API

- [ ] **2.1** Add a `GetColor` API to `DebugDrawService`.

## 3. Cleanup

- [ ] **3.1** Remove the stray blank line in `gceDefaultResourceLoaderSystem.cpp`.
    - Where: line 22

- [ ] **3.2** Remove the word "System" from `EditorCameraSystem`'s name.

## 4. Build

- [ ] **4.1** Disable RTTI for the engine and third-party libraries.

- [ ] **4.2** Treat warnings as errors for the engine on all compilers.
    - Where: `Engine/CMakeLists.txt`, "Warning levels" block.
    - **Current state:**
        - MSVC already gets `/W3 /WX`.
        - GCC/Clang get nothing: `-Wall -Wextra -Wpedantic` is commented out, and there is no `-Werror`.
    - **Fix:**
        - Enable `-Wall -Wextra -Wpedantic -Werror` for the non-MSVC branch, or use
          `COMPILE_WARNING_AS_ERROR` on the `Engine` target.
        - Fix the warnings that surface first (e.g. the `GCE_BUILD_TYPE_DEBUG` redefinition seen at
          build time).
        - Apply to engine code only, not the third-party submodules.
    - **Caveat:** the options are `PUBLIC`, so they propagate to every client target that links `Engine`.
      Consider `PRIVATE` so clients opt in on their own.

## 5. Bugs / Misuse Found

*Issues spotted while reading or copying engine code. Log new discoveries here (where, what, impact).*

- [ ] **5.1** `EditorCamera` has unused members `m_LastX` / `m_LastY`.
    - Where: `Feature/Camera/EditorCamera.h` / `.cpp`
    - Initialized in the constructor, never read or written. Leftover from a mouse-look implementation that
      tracked absolute cursor position; it now uses `InputService::GetMouseDelta()`.
    - Fix: remove them.

- [ ] **5.2** `EditorCamera::SetCameraFar` silently ignores its argument.
    - Where: `Feature/Camera/EditorCamera.cpp`
    - The projection is an infinite far plane, so `GetCameraFar()` always returns infinity. Callers of the
      `ICamera` interface get no signal that the value was dropped.
    - Fix: log a warning, or document on `ICamera` that a camera may ignore far.

- [ ] **5.3** `EditorCamera::SetCameraDirection` doesn't update `m_Yaw` / `m_Pitch`.
    - Where: `Feature/Camera/EditorCamera.cpp`
    - Yaw/pitch are the source of truth for mouse-look. Setting the direction directly (e.g. by typing into
      the "Front" field in the Editor Camera panel) works until the next mouse movement, then the view snaps
      back to the old yaw/pitch.
    - Fix: derive yaw/pitch from the new direction in the setter.
    - Related: a direction parallel to the world up vector makes `cross(front, up)` zero, so the normalize in
      `HandleKeyboardInputs` produces NaN. Mouse-look clamps pitch to ±89° and avoids it. The setter doesn't.

- [ ] **5.4** `gceEditorCameraSystem.cpp` writes every camera setter back each frame from `DrawCameraPanel`.
    - Where: `System/Editor/gceEditorCameraSystem.cpp`
    - Values are read, passed through ImGui, and set again unconditionally, even when the panel is collapsed
      or nothing changed. Harmless today. It makes 5.3 worse, since the direction is re-set every frame.
    - Fix: only call the setters when ImGui reports an edit.

- [ ] **5.5** `EditorCamera.cpp` uses `std::numeric_limits` without `#include <limits>`.
    - Where: `Feature/Camera/EditorCamera.cpp`
    - Compiles only through a transitive include. Fix: add the include.
