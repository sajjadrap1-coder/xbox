# Retro library and PPSSPP fixes — development preview

## English

December 7, 2026: Windows-side repairs on a 750 GB FAT32 external drive for Xbox 360 Slim.

- Aurora: corrected stale scan-path device identifiers using the console's MountedDevices table; verified 12 game and 3 application paths. Disabled startup scan on the existing indexed drive only. A fresh setup still needs an initial scan.
- Salvia: flattened 589 N64 ROMs without renaming them; disabled recursive scanning and hid empty systems. Prepared 521 matching covers, 68 labeled local title cards and 519 matching screenshots. Images are not distributed here; obtain artwork from authorized sources and match exact ROM names.
- PPSSPP v0.96 Beta: absolute USB paths were rejected by the console. Moving 15 existing ISO files into Apps/PPSSPP beside the XEX and setting DefaultGameFolder to game:\ restored game discovery and launch.
- Performance: Ghost of Sparta requested 333 MHz emulated PSP CPU speed, but the prior configuration locked it at 111 MHz. CPUSpeed=0 allows game-selected clocks. JIT, separate CPU/I/O threads, hardware acceleration, true color and no frame skip are retained; anisotropy reduced to 2, INI logging disabled. This is not hardware overclocking. The current XEX hardcodes render dimensions of 1280x720 and non-buffered rendering.
- Open issue: after the developer logos, the game main menu still shows a black screen. The preceding log included 926 unsupported shared-depth-buffer warnings; this is not proof of causation. The upstream emulator forces RenderingMode=0 even if the INI requests 1. Buffered rendering is a diagnostic candidate, not a verified fix.
- The Settings patch adds A/Y navigation and a small settings menu in the launcher and in-game overlay. The experimental buffered patch allows mode 1 rather than forcing mode 0. Both are source-only, uncompiled and untested. No replacement XEX is provided.

## Usage (Windows, Python 3.10+)

Safely disconnect the drive from the console, connect to Windows and verify the external drive letter. Close apps using the drive. The maintenance script is separate from the installer and defaults to dry-run.

    python Retro/repair_retro.py F:/
    python Retro/repair_retro.py F:/ --local-psp --flatten-n64
    python Retro/repair_retro.py F:/ --local-psp --flatten-n64 --apply

Only use --aurora-device-id ID with the actual current console-generated USB device ID. Back up the entire drive independently. A move manifest and settings backups are stored under _Tarasheh. If a write fails, inspect the manifest and restore manually before retrying.

Use the patches against upstream v0.96 with git apply --check before applying. A compatible licensed Xbox 360 build environment is required. Do not replace a working XEX with an untested build. Respect upstream licenses.

## فارسی

- Aurora: اصلاح شناسه هارد و مسیرهای اسکن. برای نصب تازه همچنان اسکن اولیه ضروری است.
- Salvia: بهینه‌سازی مسیر ۵۸۹ بازی نینتندو و تصاویر محلی.
- PSP: اصلاح مسیر ۱۵ بازی با قرار دادن آن‌ها کنار فایل اجرایی و تنظیم مسیر game:\.
- عملکرد: حذف محدودیت ۱۱۱ مگاهرتز پردازنده مجازی PSP، حفظ کیفیت رنگ و شتاب سخت‌افزاری، بدون اورکلاک، تغییر ولتاژ یا دستکاری فن کنسول.
- صفحه سیاه پس از لوگوهای سازنده هنوز باز است. پچ آزمایشی رندر بافرشده فقط سورس است و هنوز کامپایل و تست نشده.
- پچ Settings شامل منوی تنظیمات، دکمه A و Y و بازگشت با B است. فایل اجرایی جدید تولید نشده است.

ابزار تعمیر به‌صورت پیش‌فرض فقط بررسی می‌کند. پس از تهیه بکاپ و بررسی خروجی، گزینه --apply را برای اعمال تغییرات اضافه کنید. فایل بازی، BIOS و XEX جدید در این مخزن منتشر نشده‌اند.

## Additional experimental Xbox-specific optimization

- `ppsspp-v0.96-iso-read-ahead-experimental.patch`: 64 KiB per-open-ISO read-ahead, synchronized with an Xbox critical section; no change to CSO/PBP readers. Sequential I/O can benefit; random I/O must be benchmarked.
- `ppsspp-v0.96-texture-shader-stability-experimental.patch`: releases owned textures before clearing caches, retains a reference to shared fallback textures, guards empty PNG buffers, and stops linked-shader traversal early only when there are no deferred uniform updates.
- Both are independent source patches against v0.96. Check patch application, compile and measure on real hardware before deployment. No performance gain or black-screen fix is certified. No clocks, voltage, fan settings or system firmware are changed.

اصلاحات تکمیلی: کش خواندن ISO، مدیریت مالکیت حافظه تصاویر و کاهش جست‌وجوی شیدر. این پچ‌ها هنوز کامپایل و روی کنسول آزمایش نشده‌اند.
