# CozyMarble — Game TODO

## 1. General

- [ ] **1.1** Add a custom renderer for the client.

- [ ] **1.2** Add text rendering.
    - Use HarfBuzz + FreeType.

- [ ] **1.3** Disable RTTI for all projects.

- [ ] **1.4** Refactor the debug renderer.
    - Use batch rendering.
    - Use text rendering once 1.2 is done.

## 2. Physics — Cleanup

*Fix these before building anything on top.*

- [x] **2.1** `PhysicsService::GetPhysicsSystem()` is declared but never defined.
    - Where: `cmPhysicsService.h`
    - **Why it matters:**
        - Nothing calls it yet, so the build doesn't complain.
        - It's the only planned way to reach `JPH::PhysicsSystem` / `BodyInterface`,
          which is needed to create any body.
    - **Fix (pick one):**
        - Define it, or
        - Replace it with a narrower `GetBodyInterface()`-style accessor (see roadmap 3.3).

- [x] **2.2** Shutdown order is wrong in `PhysicsService::Shutdown()`.
    - **Problem:**
        - `Shutdown()` calls `JPH::UnregisterTypes()` and deletes `JPH::Factory::sInstance`
          right away.
        - These `unique_ptr` members are only destroyed later, when `PhysicsService` itself
          is destructed: `m_PhysicsSystem`, `m_JobSystem`, `m_TemporaryAllocator`,
          `m_PhysicsDebugRenderer`
        - So the physics world (and its bodies/shapes) outlives the Factory/RTTI
          registration it depends on.
    - **Impact:**
        - Harmless today (no bodies exist).
        - Becomes a use-after-free once shapes/bodies are created.c
    - **Fix:**
        - `reset()` those four `unique_ptr`s at the top of `Shutdown()`, before
          `UnregisterTypes()` and deleting the factory.

- [x] **2.3** Debug shapes never render.
    - **Problem:**
        - `PhysicsDebugRenderer` is fully wired up (camera position is updated every frame
          in `PhysicsSystem::Update()`).
        - But nothing calls `m_PhysicsSystem->DrawBodies(...)` (or `DrawConstraints`).
    - **Fix:**
        - Add the call.
        - Put it behind a toggle (follow GCE's `StateService` pattern), not always-on.

- [x] **2.4** **DECISION NEEDED:** should physics step in `Idle` (editor) state?
    - **Current state:**
        - `cm::PhysicsSystem` is registered `runInBoth`.
        - Placed objects would fall/drift while editing a level.
    - **Likely answer:**
        - `Running`: step normally.
        - `Idle`: skip `Step()`, or step with zero gravity.

## 3. Physics — Roadmap to "Basic Physics"

*Goal: a marble rolling on static geometry, end to end. Do the steps in order.*

- [ ] **3.1** Finish all cleanup items in section 2 first.
    - Accessor (2.1)
    - Shutdown order (2.2)
    - `DrawBodies` call (2.3)
    - Idle/Running stepping policy (2.4)

- [ ] **3.2** Add a `RigidbodyComponent`.
    - ECS component, following GCE's Scene/Component pattern.
    - Holds:
        - `JPH::BodyID`
        - Shape description (sphere for marbles, box/mesh for static level geometry)
        - Motion type (Static / Dynamic)
        - Object layer
    - Register a `ComponentSerializer` so it round-trips through `.scene` JSON like the
      engine's own components.

- [ ] **3.3** Add body lifecycle management to `PhysicsService`.
    - `CreateBody(shape, transform, motionType, layer) -> BodyID`
    - `DestroyBody(BodyID)`
    - Implement with `BodyInterface::CreateBody` / `AddBody` / `RemoveBody` / `DestroyBody`.
    - Drive it from `RigidbodyComponent` construction/destruction (EnTT `on_construct` /
      `on_destroy` signals), not by hand at each call site.

- [ ] **3.4** Add a physics -> transform sync system.
    - Runs after `PhysicsService::Step()`.
    - For every entity with a dynamic `RigidbodyComponent`:
        1. Read position/rotation via `BodyInterface::GetPositionAndRotation`.
        2. Write it into `TransformComponent`.
        3. Call `Scene::SetEntityTransformDirty` so `TransformSystem` propagates it.
    - Note: writing `m_GlobalTransform` directly does NOT propagate (see root `CLAUDE.md`).

- [ ] **3.5** Add minimal test content to prove the pipeline.
    - One static box/plane body (the "table").
    - One dynamic sphere body (marble stand-in).
    - Expected result:
        - Gravity pulls the sphere down.
        - It collides with the static box.
        - It's visible via `DrawBodies` (or a regular transform-driven mesh, once available).
    - Place these in the editor (after 3.2's component + serializer exist), don't hardcode them.

- [ ] **3.6** Implement `BodyActivationListener` / `ContactListener`.
    - Only after 3.5 works end to end.
    - Currently stubs.
    - This is where gameplay detection will live, e.g.:
        - "Marble reached objective"
        - "Marble touched machine trigger"
