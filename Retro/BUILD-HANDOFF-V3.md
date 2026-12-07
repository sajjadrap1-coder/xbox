# Tarasheh PPSSPP Xbox 360 V3 — build handoff

The requested deliverable is a NEW Xbox 360 Release XEX built from this source, not a repackaged upstream executable.

- Base: https://github.com/zzikozz/ppsspp-360/tree/v0.96
- Patch: https://github.com/sajjadrap1-coder/xbox/blob/91287b1781f9b85bbafe534805a3d46a7074308c/Retro/ppsspp-v0.96-tarasheh-render-preview-v3.patch
- SHA256 of patch as downloaded: a0f20f0c95127173e07f7bf4c9dd2e05a2fb4bc81cf34b4dc85e0aa9bcd50434
- Exact submodule commits: native f9579e52c4118b0d702fea43edda26e754864bf8; ffmpeg 98750e3f31dad4223259930a6f6a3e9a7c457d6a; lang 1259baa6793adc39287328d8db4c48fcfa6f8607.

On a compatible development machine with an authorized Xbox 360 toolchain:

    git clone --recursive --branch v0.96 https://github.com/zzikozz/ppsspp-360.git
    cd ppsspp-360
    git apply --check /path/to/ppsspp-v0.96-tarasheh-render-preview-v3.patch
    git apply /path/to/ppsspp-v0.96-tarasheh-render-preview-v3.patch

Build Xbox/PPSSPP.sln, configuration Release, platform Xbox 360, using the matching C++ Xbox 360 platform targets. Keep TARASHEH_DISABLE_TILING undefined on the first attempt. Report full compile/link errors and compiler/toolchain version. Do not package games, saves, keys, or proprietary SDK components. Return only the built emulator and corresponding GPL source/patch and build log.

Status (2026-12-07): the 13 patched source files were applied to the full 6,350-file local source tree; six PPC FFmpeg libraries verified present. MSBuild 4.8 exited 1 with MSB4019 missing Microsoft.Cpp.Default.props before compilation; no XEX output. The cloud shell lacks the target SDK and direct network access. WSL on the local PC reports no distro and virtualization unavailable. Neither Nexia nor OXDK removes the XDK library dependency for this particular project. xSDK is an alternative requiring porting the D3D9 backend, not a drop-in compiler.

Hardware test after a successful build: use a separate executable/folder, keep backups, start with buffered native PSP resolution (1x), no frame skip and no hardware tuning; check Ghost of Sparta menu background, FMV-to-game transition, actual 3D gameplay, frame pacing, audio and other titles. Source validation is not a GPU test. Do not overwrite the old executable until the candidate works.
