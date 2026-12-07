# Xbox 360 gameplay rendering preview — patch order

The user's console plays FMV, displays some title-menu UI, but 3D gameplay can remain black. Some scenes also appear to load in strips. These symptoms do not prove a specific GPU cause.

Apply these source patches in order to the exact zzikozz/ppsspp-360 v0.96 tag, in a clean checkout:
1. ppsspp-v0.96-integrated-performance-settings-v2-experimental.patch
2. ppsspp-v0.96-render-target-resolve-experimental.patch
3. ppsspp-v0.96-render-copy-geometry-experimental.patch
4. ppsspp-v0.96-scissor-offset-fix.patch

Do not apply older individual patches in addition to this sequence.

Cloud validation: all 48 unified-diff hunks (36 + 8 + 4) matched uniquely and were applied sequentially to 12 original source files fetched at v0.96. This verifies textual compatibility, not compilation or rendering.

First candidate test configuration:
- RenderingMode = 1 (buffered)
- InternalResolution = 1 (native PSP)
- FrameSkip = 0
- AnisotropyLevel = 1
- Keep the existing 720p display output.
- Compare emulated CPU settings separately (222 MHz vs auto); do not change physical console clock, voltage or fan settings.
- Keep existing save data and executable backed up.

Expected diagnostic benefit: preserve the outgoing render target before switches, clear stale non-displayed draw skip state after successful FBO binding, use actual destination dimensions for offscreen blits, and refresh a sampled active framebuffer's texture snapshot. The single-surface/no-tiling macro is optional and unverified; leave it disabled in the initial build (do not define TARASHEH_DISABLE_TILING).

Important limits: Xenos eDRAM reuse, depth/stencil preservation, texture resolve semantics, API return codes and frame submission still need real device validation. The new patches have not been compiled into an XEX. No new executable is installed on USB. The original build cannot execute these C++ patches as data.

Acceptance criteria: movie-to-game transition, complete title background, visible controllable 3D gameplay, no strip artifacts, stable emulation speed/audio and measured FPS. No claim of fixed gameplay until these tests pass.

## Additional verified correction
The old StateMappingDX9.cpp used renderY for the right horizontal scissor endpoint. The patch changes that term to renderX. The standalone host test in tests/scissor_test.cpp was compiled and run on Linux with GCC C++11 and UBSan: 2 asymmetric-offset examples and 100,000 randomized integer-scale rectangles passed. This is not a GPU test. The additional patch touches a separate source file. The upstream PPSSPP360-Release branch matches v0.96; upstream v1.20.4 branch does not contain the old Xbox launcher or PPC JIT path. No new Xbox executable was produced.
