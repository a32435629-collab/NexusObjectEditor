# NexusObjectEditor

C++17 object editor core with an interactive canvas and a CPU rendering backend.

## Modules

- `Core/` — object model, IDs, geometry, transforms, registry.
- `Canvas/` — viewport, grid, zoom/pan, pointer selection, marquee and multi-object dragging.
- `Rendering/` — shape/object/selection rendering, clipping, render order and software framebuffer backend.
- `Selection/` — selection state, hit testing and marquee selection.
- `Gizmo/` — move/resize/rotate handles and transform tools.
- `Snap/` — grid and object snapping with live canvas guides.
- `Input/` — pointer events, canvas coordinate conversion and keyboard input helpers.
- `Inspector/` — object property inspection and editing.
- `Hierarchy/` — parenting, grouping and hierarchy tree.
- `History/` — undo/redo command infrastructure.
- `ObjectExplorer/` — object listing and management.
- `Tests/` — CTest test runner.

## Build

Visual Studio 2022 x64:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DNEXUS_EDITOR_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Canvas and rendering

The `Canvas` class is UI-framework independent. The host application supplies an `IRenderContext` and forwards pointer events to the canvas. `SoftwareRenderContext` is a concrete CPU framebuffer implementation that can be used for tests, previews, export, or as a reference backend.

Canvas coordinates are independent of screen coordinates. The viewport supports anchored zoom, middle-button panning, selection, shift-add, control-toggle, marquee selection, multi-object dragging and grid/object snapping. Snapping guides are rendered during a drag.

The software framebuffer stores pixels as `0xAARRGGBB`. An ImGui host can implement `IRenderContext` using its draw list without introducing an ImGui dependency into the core library.

## Desktop application (ImGui)

The Windows desktop shell is optional and uses Dear ImGui with the Win32 + Direct3D 11 backends. The core editor remains independent from ImGui.

Configure and build the application (requires network access on the first configure so CMake can fetch Dear ImGui):

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DNEXUS_EDITOR_BUILD_TESTS=ON -DNEXUS_EDITOR_BUILD_APP=ON
cmake --build build --config Release
```

Run `build\\EditorApp\\Release\\NexusObjectEditorApp.exe`.

The first desktop shell includes a hierarchy panel, a live canvas with selection, multi-selection, dragging, pan and zoom, and an inspector for transform and appearance properties. Dear ImGui is fetched only when `NEXUS_EDITOR_BUILD_APP=ON`.
