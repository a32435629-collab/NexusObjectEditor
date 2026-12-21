# NexusObjectEditor

C++ object selection and transformation editor built with Dear ImGui.

## Project structure

- `Core/` — object model, IDs, geometry, transforms, registry.
- `Selection/` — selection state, hit testing, marquee selection.
- `Gizmo/` — transform gizmos, handles, resize, rotate, pivot.
- `Rendering/` — object, shape, selection, alpha, clipping, render order.
- `Inspector/` — object property inspectors.
- `History/` — command-based undo/redo.
- `Input/` — canvas input and shortcuts.
- `Snap/` — grid and object snapping.
- `Hierarchy/` — hierarchy, grouping, parenting.
- `Tests/` — subsystem tests.

This commit establishes the directory layout only; implementation comes later.
