---
name: unreal-build
description: Resolve Unreal compilation, dependency, content generation, launch and packaging blockers.
---
Read project EngineAssociation, relevant build scripts and first actual error. Start with scripts/open_unreal.ps1 -CheckOnly; use scripts/diagnose_editor_build.ps1 for compiler logs and scripts/prepare_content.ps1 -Launch for native content. Packaging: scripts/build_windows.ps1. Consult docs/BUILD_AND_PLAY.md and docs/UE59_BUILD_AUDIT.md only as needed. UBT comes from matching engine; do not vendor binaries or change engine versions blindly. Check Rust MSVC, C++ SDK, plugins, native assets and LFS as applicable. Fix first root cause, rerun smallest relevant check. Never claim native success without actual engine exit code and launch evidence.
