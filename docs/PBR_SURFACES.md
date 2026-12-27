# Shared physical surface materials

## Purpose
Use light response and fine surface relief to make concrete, steel and fabric
read differently, without collecting bespoke large texture sets or changing
collision, patrols, level placement or visibility rules.

| Finish | Base colour | Roughness range | Metallic | Local repeats per metre |
|---|---|---:|---:|---:|
| Concrete / Stone | Existing concrete | 0.72–0.94 | 0 | 1.0 |
| Painted structural steel / Iron | Existing steel tinted by palette | 0.46–0.72 | 0 | 1.6 |
| Exposed galvanised steel / Zinc | Existing steel tinted by palette | 0.32–0.55 | 1 | 1.6 |
| Oxidised steel / Rust | Existing steel tinted by palette | 0.78–0.96 | 0 | 1.6 |
| Ripstop material library | Existing ripstop | 0.74–0.91 | 0 | 4 UV repeats (not a character binding) |
| Solid trim and indicators | Palette | 0.82 | 0 | No texture fetches |
| Practical lamps | Palette with controlled emission | 0.82 | 0 | No texture fetches |

All recipes are original procedural technical maps. The existing supplied
colour PNGs are unchanged. Four shared normal maps and five RGB-packed ORM
maps are generated deterministically (512², no alpha) into
`Saved/PBRSource`. Normal maps use the normal-map compression/sampler and
linear data; masks use masks compression/sampler and linear data; albedo is
sRGB. ORM channels are R=neutral AO (no false baked shadows), G=roughness,
B=metallic. Textures have mips and streaming enabled; original albedo tiles
mirror as intended by the source inventory, periodic data maps wrap.

The textured graphs use three texture samples and share assets across all
instances. The four normal maps and five masks add approximately 2.17 MiB
for full idealised BC5/BC1 mip chains, before engine overhead/platform
differences and excluding existing colour textures. Actual memory and GPU
time must be profiled. No per-prop material textures or displacement.

Foundry keeps the existing ISM/HISM grouping, colour tint and collision
ownership. Its four textured finishes receive one additional float per
instance: the geometric mean of the two largest metre dimensions, clamped
to 0.125–32. This approximates texture density without splitting batches,
stretching one tile over an entire large floor or projecting texture onto a
moving object's world coordinates. Extremely anisotropic faces can still
stretch: this is not face-specific UV unwrapping. Small untextured trim keeps
its inexpensive solid shader; only practical lamps use the dedicated emission shader; attached details remain removable with their
owner. Runtime-loaded material directories are explicitly cooked.

## Preparation and acceptance
Close the Unreal editor; run the ordinary open_unreal.ps1 preflight, which
generates the maps, imports/reuses textures, rebuilds the seven source-owned
material graphs and saves them. Source data hashes are in
`Saved/PBRSource/manifest.json`. `Saved/SurfacePreparation.json` enumerates
the graphs and sample counts, not shader compilation evidence. Version
generated map names when changing a recipe; do not overwrite unrelated
artist-owned packages. Partial content preparation does not regenerate these
optional presentation materials.

Verify:
* `python -m unittest discover -s tools -p "test_surface_pbr.py" -v`
  checks RGB PNG integrity, periodic gradient, normal strength, packed
  physical values, sample budget and integration contracts.
* In UE5.9 check for failed material compilation and sampler mismatches.
  Compare bare/painted/rust/concrete under a rotating light and view each
  stationary and moving instanced surface at several distances.
* Observe large faces, tile repetition, normal orientation, moving panels,
  guard silhouettes and readability. Do not change stealth visibility or
  cover to compensate for lighting/art.
* Compare frame time, shader complexity, texture memory and draw calls with
  previous build at identical settings, including lower settings. No claim
  of native shader correctness, character material integration or GPU savings
  until this evidence exists.

Reference: Epic's Unreal Engine texture asset editor and texture material
expression documentation (colour space, mip generation, texture sampling).
