# Maya Self Collision

A staged C++/OpenCL self-collision deformer for Autodesk Maya.

## Current milestone: GPU pass-through

The plug-in now has two execution layers:

- `SelfCollisionDeformer`: Maya DG node and CPU fallback.
- `SelfCollisionGPUDeformer`: `MPxGPUDeformer` override registered with Maya's deformer evaluator.

The OpenCL pass-through kernel proves that Maya can keep positions on the GPU and execute our override before collision logic is added.

## Build on Windows

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DMAYA_LOCATION="C:/Program Files/Autodesk/Maya2025"
cmake --build build --config Release
```

Expected files:

```text
build/Release/selfcol.mll
build/Release/selfcol_passthrough.cl
```

Both files must remain in the same directory.

## Maya GPU smoke test

1. Load `selfcol.mll`.
2. Enable Parallel evaluation and GPU Override.
3. Create a polygon mesh and apply `selfCollisionDeformer`.
4. Animate or move an upstream deformer so Maya evaluates the chain.

A successful GPU evaluation prints:

```text
SelfCol GPU override active: OpenCL pass-through kernel executed.
```

The mesh should remain visually unchanged at this milestone.

## Planned milestones

1. CPU node and build scaffold — complete.
2. GPU registration and OpenCL pass-through — complete.
3. Mesh topology and adjacency data.
4. GPU spatial hash.
5. Vertex-triangle narrow phase.
6. Iterative collision projection.
7. Profiling, visualization, and packaging.

> The node type ID is development-only. Obtain a unique Autodesk-issued ID before distributing the plug-in.
