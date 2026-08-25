# Maya Self Collision

A staged C++ self-collision deformer for Autodesk Maya. Phase 01 establishes the plug-in boundary, dependency-graph node, build system, collision data types, broad-phase container, solver boundary, and smoke test.

## Phase 01 status

- `selfCollisionDeformer` registers as an `MPxDeformerNode`.
- Geometry is intentionally passed through unchanged.
- Inputs: `collisionRadius`, `iterations`, `stiffness`, and Maya's inherited `envelope`.
- Spatial hash and projection solver are isolated from Maya node registration.
- Development target: Maya 2025, C++17, CMake 3.20+.

## Build on Windows

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DMAYA_LOCATION="C:/Program Files/Autodesk/Maya2025"
cmake --build build --config Release
```

The binary is emitted as `build/Release/selfcol.mll`.

## Quick Maya test

Add the build directory to `MAYA_PLUG_IN_PATH`, load `selfcol.mll`, select a polygon mesh, and run:

```python
import sys
sys.path.append(r"<repo>/scripts")
import selfcol
node = selfcol.create()
print(node)
```

For a headless smoke test:

```powershell
mayapy tests/smoke_test.py
```

## Planned phases

1. Plug-in scaffold and DG contract — complete.
2. Mesh topology cache and adjacency exclusion.
3. Broad-phase candidate generation.
4. Vertex-triangle narrow phase.
5. Iterative correction, weights, and temporal stability.
6. Parallelism, visualization, profiling, and packaging.

> The node type ID is development-only. Obtain a unique Autodesk-issued ID before distributing the plug-in.
