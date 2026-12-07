# PPSSPP upstream 1.20.4 backport review for Xbox 360

Reference: https://github.com/hrydgard/ppsspp/tree/v1.20.4 (GPL-2.0-or-later upstream source). Xbox baseline: https://github.com/zzikozz/ppsspp-360/tree/v0.96.

## Findings from source comparison

- Modern Core/HLE/ReplaceTables.cpp implements a God of War frame-rate hook that waits one PSP vblank for 60 Hz gameplay or two for 30 Hz gameplay. This is a game-function hook, not a global speed cap. It must not be blindly applied to movie playback or copied into the old core without the replacement-table and JIT integration.
- Modern assets/compat.ini identifies Ghost of Sparta USA as UCUS98737, plus other regional IDs. The 30 FPS compatibility override is optional, not default. See upstream issue https://github.com/hrydgard/ppsspp/issues/8299 and change https://github.com/hrydgard/ppsspp/pull/15640.
- Modern GPU/Common/FramebufferManagerCommon.cpp selects native resolution for certain effect buffers and has a lower-cost 16-bit pixel conversion path intended to help redundant God of War copies on low-end platforms. Its Draw abstraction is not available in the old Xbox D3D9 backend. A correct backport needs Xbox-specific format/endianness checks.
- Official low-end recommendations: https://www.ppsspp.org/docs/settings/recommended/ — use 1x/2x internal resolution, retain buffered effects when required, avoid unnecessary post-processing.
- The prototype ppsspp-v0.96-low-spec-buffered-native-experimental.patch allows native 480x272 or 960x544 buffered render targets while keeping 720p display output. It supersedes the older buffered-only patch; do not apply both.
- Current executable still forces non-buffered rendering and fast-forward frame skipping. Config changes alone cannot remove those hardcoded behaviors.

## Test order

1. Baseline: record actual FPS and emulation speed, audio, menu visibility, movie transitions, gameplay and load time for the same save/scene. Never overwrite saves.
2. Build the baseline Xbox source with a compatible licensed toolchain. Apply low-spec buffered-native patch only; set RenderingMode=1, InternalResolution=1; measure.
3. Independently test ISO read-ahead, texture ownership, shader scan, accidental fast-forward patch; resolve overlapping hunks using git apply --check.
4. Port the God of War-specific 30 FPS function hook only after verifying the exact old replacement-table/JIT and wait semantics. Keep game speed at 100%; do not use global 30 Hz emulation limit as a substitute.
5. Increase internal resolution to 2x only after stable results. No hardware clock, voltage or fan changes.

## Status

On the external drive, a reversible diagnostic profile was applied: emulated PSP CPU 222 MHz, vertex cache enabled, anisotropy 1, frame skip 0. This may improve performance or reveal new rendering issues; compare against the backed-up profile. It does not fix hardcoded rendering mode. The upstream references were fetched and inspected; the modern game hook itself is not yet ported. No XEX build or new console test was completed.

## فارسی

نسخه پایدار ۱.۲۰.۴ بررسی شد. اصلاحات اختصاصی God of War با تغییر زمان‌بندی تابع بازی انجام می‌شوند، نه کم کردن سرعت کلی شبیه‌ساز. انتقال کامل این بخش نیازمند تطبیق JIT و موتور گرافیکی PowerPC/D3D9 است. پچ آزمایشی رندر بافرشده در رزولوشن داخلی ۱x/۲x آماده است و هنوز کامپایل نشده. پروفایل سبک روی هارد اعمال شده؛ هیچ اورکلاک سخت‌افزاری انجام نشده است.
