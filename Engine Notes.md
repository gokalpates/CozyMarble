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
