# Industrial scene presentation — first rendering pass

This source-only pass establishes an original, restrained military-industrial
look: slightly cool shadows, warm practical highlights, subtle desaturation,
legible midtones and light response from shared physical materials. It neither
changes the environment layout nor copies a proprietary colour grade, LUT or
lighting setup.

## Runtime and tiers

One unbound, low-priority post-process component and one initially hidden
exponential height fog component are owned by a non-replicating presentation
actor. Both game modes install it once. Native authored shot/volume settings
can override the baseline. No collision, navigation, stealth visibility
thresholds, enemy logic, camera control, saves or progression are modified.

| Independent scalability level | Bloom intensity | SSR intensity % | Volumetric density eligibility |
|---|---:|---:|---:|
| 0 | 0 | 0 | Off |
| 1 | .18 | 25 | Off |
| 2 | .27 | 40 | .0045 if both shadow/effects tiers >=2 |
| 3 | .34 | 55 | .007 if both shadow/effects tiers are 3 |

Bloom follows post-process quality, reflections follow reflection quality;
fog follows shadow and effects quality. Values are provisional tuning
parameters, not measured output or guarantees. Default settings keep
reflection quality at 0 and fog off; F6 cycles the existing presets.

- Screen-space reflections use the existing opaque physically based
  materials. The roughness cutoff is .60: matte concrete, fabric and rust
  do not become glossy just to make the space shiny. SSR cannot show
  off-screen geometry. Global clip plane and planar reflections remain
  disabled because the renderer would otherwise incur extra cost, even
  before a useful planar capture is placed. Review specific mirror/flat
  water surfaces on native captures before authorising a dedicated planar
  pass. If needed later: one bounded nearby capture at a time, deliberately
  limited resolution/distance, High/Ultra only, A/B profile the GPU.
- Only the existing practical lamp finish selects M_PracticalLamp; its
  untextured emissive strength is 3.5, sourced from the existing palette.
  The old seven-times base-colour multiplier is removed. Bloom threshold
  is 1.4; the remaining scenery has no added emission. Bright direct
  highlights may also exceed that threshold. Indicators retain their own
  existing visible colours and actual lights.
- Atmospheric scattering is .48 for explicitly registered stationary
  exterior/roof practicals; other procedural light creation sites opt out,
  including animated indicators. No additional volumetric shadows and no
  changes to existing surface shadow flags. Fog is globally height-based
  when enabled, not a true local volume, but activates only within 12m of
  an approved light, when both player and camera overhead probes see
  clearance and quality is sufficient. The computed volumetric distance
  is 18m; low density, extinction .32 and opacity .06 on the non-volumetric
  portion are starting values. Two probes are an approximation, not proof
  of an outdoor space; native review must check occlusion and fog bleed.
- Aiming, firing, injury, evasion, binoculars, combat alert and death use a
  clarity-first profile: no vignette or fog, neutral colour, reduced bloom
  and somewhat reduced reflections. The sampled state updates every .1s;
  the effect returns gradually. Optional mode defaults to clarity.
  Motion blur, chromatic aberration and lens flares are disabled by the
  baseline; exposure remains stable under existing project settings.

## Validation

Run `python -m unittest discover -s tools -p "test_scene_presentation.py" -v`.
The portable test enumerates 10,368 quality/clarity combinations and
source tests verify material selection, quality gates and instancing-neutral
integration. Source tests cannot prove native compile, blending, surface
shading, fog visibility, or actual frame time.

After rebuilding and full content preparation:
1. Check for material errors and confirm the seven shared surface packages
   in Saved/SurfacePreparation.json (including M_PracticalLamp).
2. Use F6 through Performance, Balanced, High and Ultra. Capture equivalent
   views before/after and both shoulders, at 720p and 1080p. In High/Ultra,
   approach a registered practical in open space, move under overhead
   geometry, aim or trigger an alert: atmosphere should withdraw. Inspect
   for light bleed, smearing, clipped highlights, dark silhouettes, fog
   transitions, SSR falloff/off-screen artefacts and preserved visual cues.
3. Compare GPU frame time, draw calls and texture memory with fixed camera
   and resolution. Launch with -MGNoScenePresentation to disable the
   controller; set Reflection Quality 0 as well to disable the renderer's
   default SSR when comparing. Existing emissive material persists in this
   A/B mode; compare the previous revision for fully original output.
4. Use the less expensive settings or lower parameters if readability or
   GPU cost fails; don't adjust guard detection to compensate.

Source references: Epic Engine 5.9 post-process, screen-space/planar
reflection, and volumetric fog documentation. No claim of shader
verification, performance, native capture or final visual approval.
