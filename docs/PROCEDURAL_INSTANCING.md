# Procedural instancing — fixed environment and owned kit parts

**Status:** source implemented; UE 5.9 compilation, runtime registration,
visual parity and profiling still require the Windows playtest. This is a
rendering/workflow optimisation, not a change to any layout, interaction,
sightline, mission event, asset licence or quality approval.

## Architecture

The project already generates kit pieces through Foundry's actor-local
instanced-static-mesh (ISM) groups. The new shared fixed-geometry path
complements this existing system:

- Builders explicitly opt in immutable architecture using
  `SpawnFixedBlock` or `FixedBox` instead of the methods that return a
  mutable actor/component handle. The current pass migrates 64 campaign
  call sites and 20 optional-mode call sites. The actual number of instances
  depends on the generated layout and is logged at startup.
- Queue the original meshes during construction and flush once, before
  player interaction. Group compatible visible single-slot meshes by
  exact mesh, default material, shadow policy and 32 m XYZ world cell.
  Negative world cells use floor division. Keep singleton, custom-material,
  attached, unsupported or invalid pieces local.
- Each batch owns a render-only component with no collision, overlaps or
  navigation contribution. Add all transforms in one operation relative to
  the cell origin, register, and verify the installed count and every
  world transform. Only then hide each original visual. Failed groups leave
  all original visuals, collision and tags intact.
- Original blocking actors remain collision, camera, acoustics, raycast,
  interaction and navigation authorities. This reduces eligible **render
  components**, not collision actor count. Do not move, hide, recolour or
  destroy a pooled fixed piece independently; any future dynamic piece
  must stay on the ordinary builder path. In particular, actors tracked by
  gameplay, gates, destructible panels, hazards, equipment, skeletal
  characters, animated props, and moving lift/transfer pieces remain
  individual or actor-local.
- Foundry uses hierarchical instancing (HISM) for dense stationary groups
  at 256 instances or more, otherwise retains ISM. Its world-coordinate
  construction and palette grouping remain unchanged; movable local
  batches, including the repositioned link layer, stay ISM. A failed build
  rolls back its newly created group components rather than deliberately
  hiding the parent proxy. The opening's repeated request for an identical
  whole-world art layer reuses the first successful stationary owner.
  All original floor collision proxies remain.
- Spatial size, grouping threshold and hierarchy threshold are provisional
  performance parameters, not universal optimisation targets. The subsystem
  intentionally introduces no random content, runtime geometry regeneration,
  external plugin requirement, or save-file state.

## Runtime evidence required

Run normal Windows preflight and open the project:

~~~bash
git pull --ff-only origin main &&
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/open_unreal.ps1 -UnrealRoot "C:\Users\Elliot\Epic Games\UE_5.9"
~~~

In the Output Log, find `MG_INSTANCING_FIXED` (candidate, batched,
group, hierarchy and retained counts), `MG_INSTANCING_FOUNDRY` (dense-layer
instance and component count), and `MG_INSTANCING_LAYER` (whole-layer reuse).
A zero batched count is not success: check the startup path, shader compatibility
and fallback reasons before making further changes. Some candidates legitimately
remain visible as original renderers. These logs certify registration counts
and transform matching only, not correct rendered materials.

Use the same resolution, graphics preset, camera route, checkpoint and
hardware for comparisons. Close the Editor between runs. The command-line
switch `-MGNoFixedInstancing` disables the new pooled visuals, dense HISM
selection and new duplicate-layer optimisation; existing Foundry actor-local
ISM still operates. Pass the switch to the Unreal Editor executable when
launching a comparison session. Use `stat unit`, `stat RHI`,
`stat SceneRendering` and Unreal Insights to record frame time, draw calls,
render-thread time, GPU time, primitives and startup build cost.
Do not infer a performance gain from source counts alone.

Check:

1. New campaign and checkpoint resume, alternate startup modes, and optional
   transfer, including re-entry and reset. No duplicate or missing visuals.
2. Geometry/lighting parity from both camera shoulders and at long range.
   No z-fighting, missing shadows or fast-moving object left behind.
3. Wall/cover collision, guard sight, bullet traces, noise surface tags,
   and camera obstruction. Original distinct actor IDs must continue to
   distinguish a muzzle obstruction from the intended trace target.
4. Gate motion, destructible panel removal, disappearing items, dynamic
   hazards, console changes and movable lift geometry remain independent.
5. Compare packaged and editor runs on the target PC and lower quality
   settings. Expand to additional fixed detail only after capture and profiling.

Portable checks: `python -m unittest discover -s tools -p "test_procedural_instancing.py" -v`.
No Unreal build or performance numbers are claimed by these tests.
