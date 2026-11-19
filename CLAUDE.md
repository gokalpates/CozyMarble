# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

CozyMarble is a game (marbles pushed from a start point to an objective by player-placed machines) built as a single client application on top of **GCE**, a custom C++20 Vulkan engine that lives as a git submodule at `CozyMarble/ThirdParty/GCE` (its own `CLAUDE.md` documents the engine itself — read it when working on engine internals rather than the game layer). Physics uses **JoltPhysics**, also a submodule, at `CozyMarble/ThirdParty/JoltPhysics`.

Gameplay (marbles, machines, objectives) is not implemented yet — current work is the foundational architecture, principally the physics integration layer under `CozyMarble/{Include,Source}/Physics`.

## Build

```
git submodule update --init --recursive   # first checkout only
cmake --preset linux-x64-debug
cmake --build Output/Build/linux-x64-debug
```

Other presets: `linux-x64-release`, `windows-x64-debug`, `windows-x64-release` (Linux: Ninja + GCC; Windows: Ninja + MSVC). `CMAKE_BUILD_TYPE` drives GCE's own required-build-type check (see GCE's `CLAUDE.md`) and, in `CozyMarble/CMakeLists.txt`, toggles Jolt's `USE_ASSERTS`/`GENERATE_DEBUG_SYMBOLS`/`PROFILER_IN_DEBUG_AND_RELEASE` cache variables.

New source/header files must be added explicitly to the `add_executable(CozyMarble ...)` file list in `CozyMarble/CMakeLists.txt` — there's no globbing, same convention as the engine's own `CMakeLists.txt`.

There is no test suite in this repository currently.

### Running

The binary needs a project directory passed via `--path` (GCE's `m_ProjectDirectory` sandbox boundary — see GCE's `CLAUDE.md`), resolved relative to its working directory. `.vscode/launch.json` runs it as:

```
Output/Build/linux-x64-debug/CozyMarble/CozyMarble --path <repo>/CozyMarble/Resource/
```
with cwd set to `Output/Build/linux-x64-debug/CozyMarble/`. `CozyMarble/Resource/` is gitignored (per-checkout content, not checked into the repo), matching GCE's `ClientAsset/` pattern. Game models live in `CozyMarble/Resource/ClientAsset/Model/`, which has its own local `CLAUDE.md` describing the art pipeline: Blender/Blender MCP authoring, folder layout, style, and glTF export settings.

## Architecture

### CMake layout

Root `CMakeLists.txt` just adds the `CozyMarble` subdirectory, which builds one executable target (`CozyMarble`), `add_subdirectory`s the GCE submodule (produces the `Engine` static library target) and the JoltPhysics submodule (`ThirdParty/JoltPhysics/Build`, produces `Jolt`), and links both `PRIVATE` into the executable. `DOUBLE_PRECISION` is forced `ON` for Jolt — this matches GCE's own use of `glm::dvec3`/`dmat4` world transforms for large-world precision (see GCE's `CLAUDE.md`, "Large-world precision"), so Jolt and the engine agree on precision for positions passed between them (e.g. camera position into the physics debug renderer).

Code is split into `Include/` and `Source/`, each mirrored by subdirectory: `Core`, `Feature`, `System`, `Physics`, `Scene`. `Scene/Component` (header-only, like the engine's `Scene/Component`) holds the client's ECS components: currently the physics shape components `cm::SphereShapeComponent` (`m_Radius`) and `cm::BoxShapeComponent` (`m_HalfExtents`), which describe geometry only, and `cm::RigidbodyComponent`, which holds body traits only: `cm::MotionType` (`Physics/cmMotionType.h`, `Static`/`Kinematic`/`Dynamic`, with `MotionTypeToString`/`MotionTypeFromString` and `ToJoltMotionType`), friction, restitution and mass (dynamic only). The object layer is deliberately not stored — it's derived from the motion type — and there's no sensor flag (`Notes.md` 1.1). `cm::PhysicsBodyComponent` is runtime-only (no serializer, no inspector) and holds the entity's `JPH::BodyID`; `PhysicsSystem` adds it when it creates the body. Scene-specific systems go under `System/Scene` (in both `Include/` and `Source/`); general systems stay directly in `System`. `Feature` mirrors the engine's `Feature` directory for reusable non-system building blocks: currently `Feature/Camera/cmGameCamera.h` (`cm::GameCamera`, a copy of `gce::EditorCamera` — reverse-Z infinite projection, WASD/mouse-look helpers). `SceneSystem` owns one, registers it as the active camera in `Initialize()` (`RegisterCamera`) and drives it each `Update()` (`UpdateCamera`); it also hides the cursor on entering `Running` and restores it on exit. It no longer creates any physics bodies; bodies come from editor-placed rigidbodies via `cm::PhysicsSystem` (`Notes.md` 1.3).

### Entry point and service composition

`Source/Core/cmCozyMarble.cpp` provides GCE's two required integration points (`ConfigureCoreServices`, `CreateClientApplication`) and defines `cm::CozyMarble : gce::Application`. `ComposeApplication()` re-declares the full system list (GCE systems are not additive/default — see GCE's `CLAUDE.md`): the usual editor systems (`Idle`-only, with the client's own `cm::EditorGameComponentInspectorPanel` structured the same way as the engine's `gce::EditorComponentInspectorPanel` — per-component `Render*ComponentPanel` methods plus a right-click Add/Remove context menu; it currently edits the sphere/box shape components, clamping sizes to Jolt's minimum convex radius and greying out both shape entries in the Add menu once the entity has either shape (one shape per entity), and the rigidbody component, where the mass field only shows for `Dynamic` bodies, see `Notes.md` 1.2) plus, in order after the editor block, `cm::CozyMarbleSystem`, `cm::PhysicsSystem`, `gce::TransformSystem`, `gce::ViewRelativeTransformSystem` (`runInBoth`), and `gce::SimulationExitSystem` (`Running`-only), then installs `gce::DefaultRenderSystem` with `SetRenderSystem` (it isn't a default: an override that leaves it out renders nothing).

`cm::CozyMarbleSystem` is the game's root application system. In `Initialize()` it first installs the scene serializer (`SetSceneSerializer()`): it builds a `gce::SceneSerializer` from a map of client `gce::ComponentSerializer`s (currently `SphereShapeComponent`, `BoxShapeComponent` and `RigidbodyComponent`, whose motion type is written by name rather than enum value) and passes it to `SceneService::SetSceneSerializer`. `SceneSerializer`'s constructor registers the engine's default component serializers before adding the extras, so engine components keep round-tripping. Scenes are only loaded/saved from the editor menu bar after all systems are initialized, so this is early enough; new client components need an entry here or they are silently dropped on save. Its other job is to register scene systems (`System/Scene`) with `gce::SystemService::AddSceneSystem` (from `RegisterSceneSystems()`, called in `Initialize()`), forwarding `gce::Services&`/`GameServices&` into their constructors. Scene systems are owned and run by `SystemService` (Running state only) — never add them via `AddApplicationSystem`, hold them as members, or call their lifecycle methods by hand.

`cm::GameServices` (`Include/Core/cmGameServices.h`) is CozyMarble's client-owned services container — the pattern GCE's own docs describe for domain state that doesn't belong in the engine (`gce::Services` is a closed struct with no client extension point). It's constructed as a member of `cm::CozyMarble` alongside the engine's `gce::Services&`, with its own `Initialize()`/`Shutdown()` called from the application's constructor/destructor, and currently owns just `PhysicsService`. Notably, GCE's `CLAUDE.md` names physics specifically as the standing example of a concern expected to start as a client service and later get promoted into the engine once its API proves reusable across client projects — `cm::PhysicsService` is deliberately following that exact path, so keep its API self-contained (constructor takes only what it needs from `gce::Services`, `Initialize`/`Shutdown` lifecycle) rather than reaching back into `CozyMarble`-specific state, in case it does get promoted later.

### Physics integration (`Include/Physics`, `Source/Physics`)

`cm::PhysicsService` owns the `JPH::PhysicsSystem` and everything Jolt needs around it: a `TempAllocatorImplWithMallocFallback`, a `JobSystemThreadPool`, and the collision-filtering triad Jolt requires at `Init()` time:
- `ObjectLayers`/`BroadPhaseLayers` (`cmObjectLayers.h`/`cmBroadPhaseLayers.h`) — currently just two layers, `NonMoving` and `Moving`. `cmObjectLayers.h` also holds `GetObjectLayer(MotionType)`, the rule for which layer a body goes on (static → `NonMoving`, otherwise `Moving`).
- `BroadPhaseLayerInterface` maps object layers to broad-phase layers 1:1.
- `ObjectLayerPairFilter`/`ObjectVsBroadPhaseLayerFilter` implement the same trivial collision matrix at both levels: `NonMoving` only collides with `Moving`; `Moving` collides with everything. Adding a new layer means updating both filters and both enums together.

`PhysicsService` also has a scene-agnostic shape API: `CreateSphereShape(radius)` and `CreateBoxShape(halfExtents)` build shapes through Jolt's `ShapeSettings::Create()` and return a `JPH::Ref<JPH::Shape>`, or `nullptr` after logging Jolt's error (e.g. a box half extent below the 0.05 convex radius). Shapes are ref-counted: a body holds its own reference, so the caller doesn't need to keep them. Bodies go through `CreateBody(const JPH::BodyCreationSettings&)`, which creates and adds the body in one call (`CreateAndAddBody`), activates it unless it's static, and returns the `JPH::BodyID` (invalid, with an error logged, if Jolt is out of bodies), and `DestroyBody(bodyId)`, which removes then destroys it. Neither takes EnTT or scene types; mapping entities to bodies belongs in `cm::PhysicsSystem`.

`BodyActivationListener` and `ContactListener` are registered on the `JPH::PhysicsSystem` but every callback is currently a stub (no-op or an unconditional accept) — this is where marble/machine gameplay logic (e.g. detecting a marble reaching its objective, or a machine's trigger volume) will eventually hook in.

`PhysicsDebugRenderer : JPH::DebugRendererSimple` bridges Jolt's debug draw calls to `gce::DebugDrawService`, converting Jolt's `RVec3`/`Color` into `glm::dvec3`/`glm::vec4` per call. `DrawText3D` is not implemented yet. It needs the live camera position (`SetCameraPos`, called every frame) for Jolt's LOD-based debug draw culling.

`cm::PhysicsSystem` (`ISystem`, not to be confused with `JPH::PhysicsSystem`) is the per-frame bridge, registered `runInBoth`. Each `Update()`, in both states, first runs `CreateBodies()`: for every entity with `TransformComponent` + `HierarchyComponent` + `RigidbodyComponent` but no `PhysicsBodyComponent`, it skips non-root entities (`m_DepthLevel != 0`, with a warning — it reads the *local* transform, which is only world-space on roots) entities with no shape, and entities whose shape or body Jolt rejects (all with a warning, retried every frame), builds the sphere or box shape from the component (sphere checked first; transform scale is not applied yet), fills `BodyCreationSettings` from the transform and rigidbody (motion type via `ToJoltMotionType`, layer via `GetObjectLayer`, friction, restitution, mass override for dynamic bodies, the entity in `mUserData`), and adds `PhysicsBodyComponent` with the new ID. Because this also runs in `Idle`, bodies exist in the editor too; they are built once and don't follow later edits to the components or transform. In `Idle` only, it also calls `RenderPhysicsSettingsPanel()`, an ImGui "Physics Settings" window whose "Draw Settings" section edits the member `m_DrawSettings` (`JPH::BodyManager::DrawSettings`; only shape, bounding box and velocity are exposed for now; when shapes are drawn, Fill/Wireframe radio buttons set `mDrawShapeWireframe`. `InitializeDrawSettings()`, called from `Initialize()`, sets the defaults: shapes hidden, wireframe when shown, one random color per body instance (`EShapeColor::InstanceColor`)). In both states `DebugDrawBodies()` calls `PhysicsService::DebugDraw(m_DrawSettings, cameraPosition)` with the active camera position from `gce::CameraService` — the service doesn't pick what gets drawn, the caller does. Only while the simulation state is `Running` does it then call `UpdatePhysics()` (delta time from `gce::StatisticsService` into `PhysicsService::Step`, one Jolt collision step), so in `Idle` bodies don't fall or drift while editing — followed by `UpdateTransforms()`, which writes each *active* (awake, non-static) body's Jolt position/rotation back into its entity's `TransformComponent` local position and Euler rotation (degrees, same quaternion convention as `gce::TransformSystem`) and calls `Scene::SetEntityTransformDirty`, so `TransformSystem` propagates it the same frame. Writing local values is only correct because bodies are root-only. Play mode is sandboxed by GCE's scene snapshot (`Notes.md` 1.8 / 4.7), so physics-moved transforms are reverted on Stop. But nothing destroys bodies yet: the restore drops each entity's runtime `PhysicsBodyComponent` while its Jolt body stays in the world, and `CreateBodies()` then builds new ones, so every Play/Stop cycle leaves a set of orphaned bodies behind until `on_destroy<PhysicsBodyComponent>` is connected (`Notes.md` §1, "Removal").

`JPH::Trace`/`JPH::AssertFailed` are redirected to `gce::LoggerService` (via a file-local `JoltImplementationLoggerService` pointer set in `PhysicsService::Initialize`) so Jolt's own logging/assert output goes through the engine's logger rather than stdout.

### Notes file

`Notes.md` at the repo root tracks all outstanding work in one place: the physics integration design and its remaining steps (§1), game TODOs (§2), engine TODOs (§3), and GCE bugs/misuse found while working (§4) — check it for context on known-incomplete pieces before assuming something unfinished is a bug.

## Conventions

Same as GCE: `cm` prefix on filenames (`cmFoo.h`), PascalCase types/methods, `m_` prefix on members. Style is enforced via the root `.clang-format` (Google base, 4-space indent, 128 col limit, Allman braces, access modifiers indented) — run `clang-format` rather than hand-matching style.
