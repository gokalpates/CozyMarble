---
name: create-system
description: Create a new CozyMarble gameplay system (gce::ISystem) - generates the header/source boilerplate, registers the files in CMakeLists.txt, and adds it to CozyMarble::ComposeApplication (application systems) or registers it with gce::SystemService wherever scene systems are registered (scene systems). Use when the user asks to create/add/scaffold a new system.
argument-hint: <SystemName> [idle|running|both] [services...]
---

# Create a CozyMarble system

Scaffold a new `gce::ISystem` implementation in the `cm` namespace and wire it into the application.

Arguments: `$ARGUMENTS`

## 1. Resolve inputs

From the arguments (or the user's request), determine:

- **Name** - PascalCase class name. Append `System` if the user didn't (e.g. `Marble` -> `MarbleSystem`). Files are `cm<Name>.h` / `cm<Name>.cpp`.
- **Directory** - `<Dir>` is `System/Scene` for scene-specific systems (logic tied to a particular scene's content/gameplay), otherwise `System`. If it isn't clear which, ask.
- **Simulation state** - scene systems (`System/Scene`) have none: skip this and don't ask. Application systems: `runInIdle`, `runInRunning`, or `runInBoth`. If not given, ask. Rule of thumb: editor-only tooling -> Idle, gameplay logic -> Running, things that must work in both (rendering helpers, physics) -> Both.
- **Services** - which `gce::Services` getters (e.g. `GetCameraService()`, `GetStatisticsService()`) and/or `cm::GameServices` getters (e.g. `GetPhysicsService()`) it needs. If not specified, generate with no service members; don't invent dependencies. Verify each getter actually exists by grepping `gceServices.h` (under `CozyMarble/ThirdParty/GCE/Engine/Include/Core/`) and `CozyMarble/Include/Core/cmGameServices.h` before using it.

Don't overwrite: if `CozyMarble/Include/<Dir>/cm<Name>.h` already exists, stop and tell the user.

## 2. Header - `CozyMarble/Include/<Dir>/cm<Name>.h`

```cpp
#pragma once

#include <Core/gceISystem.h>
#include <Core/gceServices.h>

#include "Core/cmGameServices.h"   // only if the system uses GameServices

namespace cm
{
    class <Name> : public gce::ISystem
    {
        public:
            <Name>(gce::Services& services);                              // or (gce::Services& services, GameServices& gameServices)
            ~<Name>() override;

            void Initialize() override;
            void Update() override;
            void Shutdown() override;

        private:
            // One reference member per service, e.g.:
            // gce::CameraService& m_CameraService;
            // PhysicsService& m_PhysicsService;
    };
}  // namespace cm
```

- Constructor takes `gce::Services&` always; add `GameServices&` as the second parameter **only** if a game service is used.
- Store services as reference members (`m_` prefix), never store the whole `Services` container.
- If there are no service members, omit the `private:` section entirely.

## 3. Source - `CozyMarble/Source/<Dir>/cm<Name>.cpp`

```cpp
#include "<Dir>/cm<Name>.h"

namespace cm
{
    <Name>::<Name>(gce::Services& services)
        : m_CameraService(services.GetCameraService())
    {
    }

    <Name>::~<Name>()
    {
    }

    void <Name>::Initialize()
    {
    }

    void <Name>::Update()
    {
    }

    void <Name>::Shutdown()
    {
    }
}  // namespace cm
```

If there are no services, the constructor has no initializer list and the `services` parameter should be left unnamed (`<Name>::<Name>(gce::Services&)`) to avoid an unused-parameter warning.

## 4. Register in `CozyMarble/CMakeLists.txt`

There is no globbing. In the `add_executable(CozyMarble ...)` list:
- add `"Include/<Dir>/cm<Name>.h"` right after the last `Include/<Dir>/` entry (or, if there is none yet, after the last `Include/System/` entry),
- add `"Source/<Dir>/cm<Name>.cpp"` right after the last `Source/<Dir>/` entry (or, if there is none yet, after the last `Source/System/` entry).

Keep the existing one-space indentation and quoting style.

## 5a. Scene systems (`<Dir>` is `System/Scene`) - register with `gce::SystemService`

Scene systems are owned and run by `gce::SystemService`. Do **not** add them to `ComposeApplication()`, do **not** hold them as members of another system, and do **not** call their `Initialize`/`Update`/`Shutdown` manually.

Where registration happens can move over time, so don't assume a file - find it:

- `grep -rn "AddSceneSystem(" CozyMarble/Source` and register next to the existing calls. If there are no existing calls, or they're spread across several places with no obvious fit, ask the user where to register.
- Add `#include "System/Scene/cm<Name>.h"` with that file's other `"System/Scene/..."` includes.
- Add the call, using whatever names that file uses for the `gce::SystemService` and the service containers:
  ```cpp
  <systemService>.AddSceneSystem("<Display Name>", std::make_unique<<Name>>(<coreServices>));
  // or, with game services:
  <systemService>.AddSceneSystem("<Display Name>", std::make_unique<<Name>>(<coreServices>, <gameServices>));
  ```
  `<Display Name>` is the class name split into words (`SceneSystem` -> `"Scene System"`). It's the registry key, so check the grep results to make sure it isn't already used.
- If the registering code doesn't have access to a container the new system needs (e.g. no `GameServices&`), propagate it into that code rather than changing the scene system's constructor.

Then skip to step 6.

## 5b. Application systems (`<Dir>` is `System`) - add to `CozyMarble/Source/Core/cmCozyMarble.cpp`

- Add `#include "<Dir>/cm<Name>.h"` with the other `"System/..."` includes (after `#include "Core/cmGameServices.h"`).
- Add an `AddApplicationSystem` call in `ComposeApplication()`:
  ```cpp
  AddApplicationSystem(std::make_unique<<Name>>(m_CoreServices), runInXxx);
  // or, with game services:
  AddApplicationSystem(std::make_unique<<Name>>(m_CoreServices, m_GameServices), runInXxx);
  ```

**Order matters** - systems update in the order they're added. Default placement: in the gameplay block, right after `PhysicsSystem` and before `gce::TransformSystem`, so the new system's changes to transforms are picked up the same frame. Never put it before `DefaultResourceLoaderSystem`/`SimulationControllerSystem`, and never after `gce::SimulationExitSystem` (the `SetRenderSystem` call stays last). If the system's purpose suggests a different spot (e.g. editor panel -> with the editor systems; needs final world transforms -> after `ViewRelativeTransformSystem`), place it there and say why.

## 6. Finish

1. Run `clang-format -i` on the two new files and whichever file you registered in (`cmCozyMarble.cpp` for application systems, or the file containing the `AddSceneSystem` calls for scene systems).
2. Build: `cmake --build Output/Build/linux-x64-debug` (reconfigure with `cmake --preset linux-x64-debug` first if the build dir doesn't exist). Fix any errors.
3. Report to the user: the files created, for application systems the simulation state chosen and where it sits in the update order (for scene systems, the name it was registered under), and whether the build passed.
