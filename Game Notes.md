# CozyMarble — Game TODO

## 1. General

- [ ] **1.1** Add a custom renderer for the client.

- [ ] **1.2** Add text rendering.
    - Use HarfBuzz + FreeType.

- [ ] **1.3** Disable RTTI for all projects.

- [ ] **1.4** Refactor the debug renderer.
    - Use batch rendering.
    - Use text rendering once 1.2 is done.

- [ ] **1.5** Treat warnings as errors for the game.
    - Where: `CozyMarble/CMakeLists.txt`, on the `CozyMarble` target only. It currently sets no warning flags.
    - Enable `-Wall -Wextra -Wpedantic -Werror` on Linux and `/W4 /WX` on Windows, or use
      `COMPILE_WARNING_AS_ERROR`.
    - Keep it off the Jolt and GCE targets so third-party warnings don't break the build.
    - Fix the warnings that surface first. Mind the engine's `PUBLIC` `/W3 /WX` on MSVC (see Engine Notes 4.2).

## 2. Physics — Roadmap to "Basic Physics"

*Goal: a marble rolling on static geometry, end to end. Do the steps in order.*

- [ ] **2.1** Add a `RigidbodyComponent`.
    - ECS component, following GCE's Scene/Component pattern.
    - Holds:
        - `JPH::BodyID`
        - Shape description (sphere for marbles, box/mesh for static level geometry)
        - Motion type (Static / Dynamic)
        - Object layer
    - Register a `ComponentSerializer` so it round-trips through `.scene` JSON like the
      engine's own components.

- [ ] **2.2** Add body lifecycle management to `PhysicsService`.
    - `CreateBody(shape, transform, motionType, layer) -> BodyID`
    - `DestroyBody(BodyID)`
    - Implement with `BodyInterface::CreateBody` / `AddBody` / `RemoveBody` / `DestroyBody`.
    - Drive it from `RigidbodyComponent` construction/destruction (EnTT `on_construct` /
      `on_destroy` signals), not by hand at each call site.

- [ ] **2.3** Add a physics -> transform sync system.
    - Runs after `PhysicsService::Step()`.
    - For every entity with a dynamic `RigidbodyComponent`:
        1. Read position/rotation via `BodyInterface::GetPositionAndRotation`.
        2. Write it into `TransformComponent`.
        3. Call `Scene::SetEntityTransformDirty` so `TransformSystem` propagates it.
    - Note: writing `m_GlobalTransform` directly does NOT propagate (see root `CLAUDE.md`).

- [ ] **2.4** Add minimal test content to prove the pipeline.
    - One static box/plane body (the "table").
    - One dynamic sphere body (marble stand-in).
    - Expected result:
        - Gravity pulls the sphere down.
        - It collides with the static box.
        - It's visible via `DrawBodies` (or a regular transform-driven mesh, once available).
    - Place these in the editor (after 2.1's component + serializer exist), don't hardcode them.
    - **Stopgap in place:** `SceneSystem::CreateBodies()` / `DestroyBodies()` currently hardcode a
      static platform, a sphere dropped from 10 m, and a box dropped from 15 m (offset in xz). Remove them once the editor-placed
      version works.

- [ ] **2.5** Implement `BodyActivationListener` / `ContactListener`.
    - Only after 2.4 works end to end.
    - Currently stubs.
    - This is where gameplay detection will live, e.g.:
        - "Marble reached objective"
        - "Marble touched machine trigger"
