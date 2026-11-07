# CozyMarble — Notes

Open work for the game and for GCE, in one place. Log new engine bugs in §4.

## 1. Physics Integration

*Goal: a marble rolling on static geometry, end to end. Do the steps in order.*

*Design: the Jolt world is a runtime copy of the scene. Components are the authored, saved source of truth. Bodies
are built from them when entering `Running` and destroyed when leaving it, so there are no bodies in `Idle`. The
current `SceneSystem` stopgap already works this way, which is why the `Idle` physics debug draw shows nothing.*

- [ ] **1.1** Split authored data from runtime state.
    - [x] Shape components (authored, serialized): `SphereShapeComponent` (marbles), `BoxShapeComponent` (static
      geometry). Geometry only. Mesh shapes for level geometry can come later.
    - [x] `RigidbodyComponent` (authored, serialized): motion type (`cm::MotionType`: static / kinematic / dynamic),
      friction, restitution, mass (dynamic only). A body is a rigidbody plus exactly one shape component.
        - Derive the object layer from the motion type instead of storing it (static → `NonMoving`, otherwise
          `Moving`), so it can't be set wrong.
        - No sensor flag: sensors will come from gameplay components (objective, machine trigger, kill zone) whose
          presence sets `mIsSensor` at body creation, since friction/restitution/mass mean nothing on a sensor.
    - `PhysicsBodyComponent` (runtime only, never serialized): holds only the `JPH::BodyID`.
        - Saved scenes and play-mode snapshots then never contain body IDs from an old run.
    - [x] `RigidbodyComponent` serializer in `CozyMarbleSystem::SetSceneSerializer()`.

- [ ] **1.2** Edit rigidbodies in the editor, without engine changes for now.
    - The engine's inspector can't show client components. Stopgap: an `Idle`-only CozyMarble ImGui panel that finds
      the selected entity through `gce::EditorSelectedEntityTag`, edits its `RigidbodyComponent`, and has an
      "Add Rigidbody" button. Move it into the engine once it has proven useful.
    - Collider preview in `Idle`: draw from component data. `DebugDrawService::DrawSphere` for spheres; for boxes,
      draw 12 lines between the rotated corners (`DrawAlignedBox` ignores rotation).

- [ ] **1.3** Create bodies lazily in `cm::PhysicsSystem`.
    - Give `PhysicsService` a scene-agnostic body API: `CreateBody(...) -> BodyID` and `DestroyBody(BodyID)`, built on
      `BodyInterface::CreateBody` / `AddBody` / `RemoveBody` / `DestroyBody`. Keep EnTT and scenes out of it so it
      stays promotable into GCE. The scene bridge lives in `cm::PhysicsSystem`.
    - Each frame while `Running`, create bodies for entities that don't have one yet:
      ```cpp
      auto pending = registry.view<RigidbodyComponent, gce::TransformComponent>(entt::exclude<PhysicsBodyComponent>);
      for (auto entity : pending) { /* create body, then */ registry.emplace<PhysicsBodyComponent>(entity, bodyId); }
      ```
        - This covers scenes loaded from disk, a marble spawned on Play, machines placed at runtime, and shape
          edits mid-play (remove `PhysicsBodyComponent` → rebuilt next frame).
        - Used instead of `on_construct`, which can fire before the entity's `TransformComponent` is deserialized.
    - Removal: connect `on_destroy<PhysicsBodyComponent>` to remove and destroy the body.
        - Now urgent: the play-mode snapshot restore (4.7) clears the registry on Stop, which drops every
          `PhysicsBodyComponent` but leaves its Jolt body in the world. `CreateBodies()` then builds new ones, so each
          Play/Stop cycle adds a set of orphaned bodies (and orphaned dynamic ones simulate on the next Play).
          `registry.clear()` fires `on_destroy`, so this listener fixes it. Connect/disconnect it per scene from
          `PhysicsSystem::AddSceneSwitchHooks` (`SceneService::AddSceneSwitchHooks`).
    - On leaving `Running` or an active-scene change: destroy every body and disconnect the signal. Detect both in
      `Update()`. Don't call `SimulationStateService::SetStateSwitchHooks` (see 4.6).
    - Store the entity in `BodyCreationSettings::mUserData`. Contact events only give you bodies.
    - Rigidbodies only on root entities: Jolt works in world space and `TransformComponent` stores local values; on
      root entities the two are the same. Children are fine (a visual mesh under the marble follows through
      `TransformSystem`). Log a warning if a rigidbody has a parent.
    - Apply transform scale to the shape dimensions at creation. Jolt bodies have no scale.
    - [x] Stopgap removed: the hardcoded bodies in `SceneSystem` (static platform, sphere from 10 m, box from 15 m)
      are gone. Place the equivalents in the editor instead. Expected: gravity pulls the sphere down onto the
      platform, visible via `DrawBodies`.

- [ ] **1.4** Write transforms back after each step.
    - Iterate only bodies that moved: `GetActiveBodies(EBodyType::RigidBody, ids)` skips sleeping and static ones.
      Read each with `BodyInterface::GetPositionAndRotation` and map it back to its entity through `mUserData`.
    - Conversions, using the same Euler convention as `TransformSystem`:
      ```cpp
      // GCE → Jolt
      glm::dquat q = glm::dquat(glm::radians(transform.m_LocalRotation));
      JPH::Quat rotation(static_cast<float>(q.x), static_cast<float>(q.y), static_cast<float>(q.z), static_cast<float>(q.w));

      // Jolt → GCE: glm's constructor order is (w, x, y, z)
      glm::dquat back(rotation.GetW(), rotation.GetX(), rotation.GetY(), rotation.GetZ());
      transform.m_LocalRotation = glm::degrees(glm::eulerAngles(back));
      scene.SetEntityTransformDirty(entity);   // writing m_GlobalTransform directly does NOT propagate
      ```
    - Keep the current system order in `ComposeApplication`: `SimulationControllerSystem` (runs the scene system's
      gameplay update) → `PhysicsSystem` → `TransformSystem` → `ViewRelativeTransformSystem`.
    - Euler round-trips can wobble near ±90° pitch. If that shows (e.g. on a textured marble), the real fix is an
      engine change: store rotation as a quaternion in `TransformComponent` and use Euler only in the inspector.

- [ ] **1.5** Use a fixed timestep.
    - `PhysicsService::Step` passes the variable frame delta to Jolt, so the same layout can give different results
      on different runs.
      ```cpp
      constexpr double kFixedStep = 1.0 / 60.0;
      m_Accumulator = std::min(m_Accumulator + frameDelta, kFixedStep * 4);   // avoid the spiral of death
      while (m_Accumulator >= kFixedStep)
      {
          m_PhysicsSystem->Update(static_cast<float>(kFixedStep), 1, m_TemporaryAllocator.get(), m_JobSystem.get());
          m_Accumulator -= kFixedStep;
          ++m_StepCount;
      }
      ```
    - Reset both counters whenever the bodies are rebuilt.
    - Drive machines from simulation time (`m_StepCount * kFixedStep`), not frame time. Kinematic bodies (pushers)
      need `MoveKinematic` before every sub-step.

- [ ] **1.6** Handle contact and activation events on the main thread.
    - `BodyActivationListener` and `ContactListener` are stubs today.
    - Jolt calls both from worker threads while all bodies are locked. Using the locking body interface inside a
      callback deadlocks the simulation.
    - The listeners only push `{bodyA, bodyB, type}` into a mutex-protected queue. Drain it after the step and run
      gameplay logic there (e.g. "marble reached objective", "marble touched machine trigger").
    - `OnContactRemoved` only gives body IDs, not bodies.
    - `OnBodyDeactivated` for the marble means it came to rest: a cleaner "stuck" loss condition than a timeout.
      Queue it the same way.

- [ ] **1.7** Marble body settings.
    - `mMotionQuality = EMotionQuality::LinearCast`, or a fast marble can pass straight through thin ramps.
    - Jolt has no rolling resistance, so on flat ground a marble rolls almost forever. `mAngularDamping` controls
      this; tune it live in an ImGui panel.
    - A box's half extents must be at least its convex radius (`cDefaultConvexRadius`, 0.05), or creation fails with
      "Invalid convex radius". Build shapes with `BoxShapeSettings::Create()` and log the returned error.

- [x] **1.8** Snapshot the scene when entering play mode (engine change, see 4.7).
    - Once physics writes transforms, pressing Stop leaves objects where physics put them, and a spawned marble stays
      in the editor scene. Both get saved to disk.
    - Do this right after 1.4, when the problem first shows up.

## 2. Game TODO

- [ ] **2.1** Add a custom renderer for the client.

- [ ] **2.2** Add text rendering.
    - Use HarfBuzz + FreeType.

- [ ] **2.3** Disable RTTI for all projects: game, engine and third-party libraries.
    - Note: `CozyMarble/CMakeLists.txt` currently forces Jolt's `CPP_RTTI_ENABLED` on in both build types.

- [ ] **2.4** Refactor the debug renderer.
    - Use batch rendering.
    - Use text rendering once 2.2 is done.

## 3. Engine (GCE) TODO

- [ ] **3.1** Check return values when loading default resources.
    - Log any load errors.
    - Helps catch missing or corrupted resources.

- [ ] **3.2** Add a `GetColor` API to `DebugDrawService`.

- [ ] **3.3** Remove the stray blank line in `gceDefaultResourceLoaderSystem.cpp`.
    - Where: line 22

- [ ] **3.4** Remove the word "System" from `EditorCameraSystem`'s name.

## 4. Engine Bugs / Misuse Found

*Issues spotted while reading or copying engine code. Log new discoveries here (where, what, impact).*

- [ ] **4.1** `EditorCamera` has unused members `m_LastX` / `m_LastY`.
    - Where: `Feature/Camera/EditorCamera.h` / `.cpp`
    - Initialized in the constructor, never read or written. Leftover from a mouse-look implementation that
      tracked absolute cursor position; it now uses `InputService::GetMouseDelta()`.
    - Fix: remove them.

- [ ] **4.2** `EditorCamera::SetCameraFar` silently ignores its argument.
    - Where: `Feature/Camera/EditorCamera.cpp`
    - The projection is an infinite far plane, so `GetCameraFar()` always returns infinity. Callers of the
      `ICamera` interface get no signal that the value was dropped.
    - Fix: log a warning, or document on `ICamera` that a camera may ignore far.

- [ ] **4.3** `EditorCamera::SetCameraDirection` doesn't update `m_Yaw` / `m_Pitch`.
    - Where: `Feature/Camera/EditorCamera.cpp`
    - Yaw/pitch are the source of truth for mouse-look. Setting the direction directly (e.g. by typing into
      the "Front" field in the Editor Camera panel) works until the next mouse movement, then the view snaps
      back to the old yaw/pitch.
    - Fix: derive yaw/pitch from the new direction in the setter.
    - Related: a direction parallel to the world up vector makes `cross(front, up)` zero, so the normalize in
      `HandleKeyboardInputs` produces NaN. Mouse-look clamps pitch to ±89° and avoids it. The setter doesn't.

- [ ] **4.4** `gceEditorCameraSystem.cpp` writes every camera setter back each frame from `DrawCameraPanel`.
    - Where: `System/Editor/gceEditorCameraSystem.cpp`
    - Values are read, passed through ImGui, and set again unconditionally, even when the panel is collapsed
      or nothing changed. Harmless today. It makes 4.3 worse, since the direction is re-set every frame.
    - Fix: only call the setters when ImGui reports an edit.

- [ ] **4.5** `EditorCamera.cpp` uses `std::numeric_limits` without `#include <limits>`.
    - Where: `Feature/Camera/EditorCamera.cpp`
    - Compiles only through a transitive include. Fix: add the include.

- [ ] **4.6** `SimulationStateService::SetStateSwitchHooks` only supports one subscriber.
    - Where: `Core/gceSimulationStateService.h`
    - It stores a single `std::function` per hook, and `SimulationControllerSystem` already binds it. Any other
      system that calls `SetStateSwitchHooks` silently replaces the controller's hooks, and scene systems then stop
      being initialized or shut down on play/stop.
    - Fix: keep a list of hook pairs (or return a handle to unbind). Until then, other systems must detect state
      changes themselves in `Update()`.

- [x] **4.7** Play mode changes the editor scene permanently.
    - Where: `System/Common/gceSimulationControllerSystem.cpp` (`SaveContext` / `RestoreContext`)
    - Fixed: `SaveContext` snapshots every scene into an in-memory `TextFile` through
      `SceneService::GetSceneSerializer()`. `RestoreContext` cancels any pending scene switch, switches back to the
      pre-play scene, deserializes each snapshot (`Deserialize` clears the scene first), destroys scenes created
      during play, and reloads scene resources. CozyMarble's in-game Reset can reuse the serializer the same way.
    - Contract: the game must not destroy a scene that existed before Play; restore assumes they all still exist.

- [ ] **4.8** `EditorCamera::SetCameraDirection` is overwritten by the next mouse move.
    - Where: `Feature/Camera/EditorCamera.cpp` (`SetCameraDirection`, `HandleMouseInputs`)
    - `SetCameraDirection` only assigns `m_CameraFront`. `HandleMouseInputs` rebuilds `m_CameraFront` from
      `m_Yaw`/`m_Pitch`, which still hold their old values (initially -90° / 0°), so a direction set from code
      snaps back as soon as the mouse moves.
    - Fix: in `SetCameraDirection`, derive the angles from the normalized direction
      (`yaw = degrees(atan2(d.z, d.x))`, `pitch = clamp(degrees(asin(d.y)), -89, 89)`) and rebuild the front from
      them. `cm::GameCamera` (a copy of this class) already does this.
