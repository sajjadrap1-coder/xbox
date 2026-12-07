# Tarasheh Xbox 360 Offline Installer

## English

A Windows graphical installer for preparing an external USB hard drive, flash drive or supported memory card from a locally prepared Xbox 360 homebrew bundle.

### Features
- Fully offline installation from a local Payload folder.
- Select an eligible MBR/FAT32 removable drive; system, internal and source drives are refused.
- No formatting or deleting files. Identical files are skipped, different files are preserved and reported.
- SHA-256 manifest validation, temporary-file staging, read-back checks and progress.
- Preconfigured Salvia ROM paths and PPSSPP starting directory. Aurora scan paths on a new device may need one-time setup on the console because they use console-generated device IDs.

### Requirements and usage
Windows 10/11 with Windows PowerShell 5.1 and Storage cmdlets. Prepare an MBR/FAT32 external device; individual files must be smaller than 4 GiB. Keep Install.ps1, Install Xbox 360.cmd, Payload, manifest.csv and directories.txt in the same folder. Double-click Install Xbox 360.cmd, select the device, confirm, then safely eject after verification. Games: Games for Xbox 360; roms/psp for PSP; roms/psx for PS1; roms/Genesis for Mega Drive; roms/fbneo for compatible arcade sets.

### Public source and third-party material
This repository contains installer source and documentation, not commercial games, firmware/BIOS dumps, exploit payloads or unverified third-party binaries. Obtain compatible software from authorized upstream releases and respect their licenses. The installer does not grant game licenses or make a console modification permanent. Console execution and different storage models need testing. For a fresh Aurora installation add Games (depth 3), Content/0000000000000000 (depth 4), Apps (depth 2) and enable automatic scan. An existing device's configuration may be preserved by the installer.

Upstream references: [BadBuilder](https://github.com/Pdawg-bytes/BadBuilder), [Salvia](https://github.com/danibiker/Salvia), [PPSSPP-360](https://github.com/zzikozz/ppsspp-360), [Libretro BIOS documentation](https://docs.libretro.com/library/bios/).

## فارسی

نصب‌کننده آفلاین تراشه برای آماده‌سازی هارد اکسترنال، فلش USB و کارت حافظه سازگار با Xbox 360 در ویندوز.

### امکانات
- نصب خودکار از پوشه محلی Payload، بدون اینترنت.
- انتخاب درایو خارجی با ساختار MBR و فرمت FAT32؛ درایو سیستم، داخلی و محل بسته قابل انتخاب نیست.
- بدون فرمت و بدون حذف بازی‌ها؛ فایل یکسان رد می‌شود و فایل متفاوت حفظ و در گزارش ثبت می‌شود.
- بررسی SHA-256 قبل و بعد از انتقال، نمایش پیشرفت و گزارش نصب.
- مسیر ROMهای Salvia و مسیر اولیه PPSSPP تنظیم شده‌اند. برای هارد جدید ممکن است Aurora به یک‌بار ثبت مسیر اسکن در کنسول نیاز داشته باشد، چون شناسه دستگاه در کنسول ساخته می‌شود.

### روش استفاده
در ویندوز ۱۰ یا ۱۱، هارد یا فلش MBR/FAT32 را وصل کنید. فایل Install Xbox 360.cmd را اجرا کنید، درایو صحیح را انتخاب و نصب را تأیید کنید. پس از تأیید صحت فایل‌ها، درایو را به‌صورت امن جدا کنید. بازی‌های Xbox 360 در Games، بازی‌های PSP در roms/psp، پلی‌استیشن یک در roms/psx، سگا در roms/Genesis و آرکید سازگار در roms/fbneo قرار می‌گیرند. هر فایل در FAT32 باید کمتر از ۴ گیبی‌بایت باشد.

### نسخه عمومی و حقوق نرم‌افزارها
مخزن عمومی فقط کد نصب‌کننده و مستندات را دارد؛ بازی تجاری، BIOS اختصاصی، فایل‌های اکسپلویت و باینری‌های ثالث با مجوز نامشخص منتشر نمی‌شوند. نرم‌افزارهای سازگار را از منابع مجاز و طبق مجوزشان تهیه کنید. این ابزار مجوز بازی ایجاد نمی‌کند و تغییرات کنسول را دائمی نمی‌کند. برای Aurora تازه، مسیر Games با عمق ۳، Content/0000000000000000 با عمق ۴ و Apps با عمق ۲ ثبت شوند و اسکن خودکار فعال شود. اجرای واقعی روی کنسول و مدل‌های مختلف حافظه نیازمند آزمایش است.

## Xbox Series X|S companion / نسخه سری ایکس و اس
See [Series-X-S](Series-X-S/README.md) for a separate Dev Mode media helper and bilingual guide. This is a preview, not a complete automated UWP deployment.


## Tarasheh Xbox Series Research / پژوهش نسل جدید
See [Research](Research/README.md) for the bilingual offline-usability research plan and test matrix. Initial offline activation is not implemented or verified.

بخش پژوهشی شامل برنامه آزمون کارکرد آفلاین و سازگاری نسل جدید است؛ فعال‌سازی اولیه آفلاین هنوز تأیید نشده است.


## Retro fixes — December 2026 / اصلاحات بازی‌های قدیمی

See [Retro](Retro/README.md) for the offline library repair, PSP performance profile, source-only Settings and buffered-rendering patches, and the remaining black-screen investigation. The maintenance script is separate from the installer. No new XEX has been compiled or verified.

اصلاحات مسیر بازی‌ها، عملکرد PSP و پچ‌های آزمایشی تنظیمات و صفحه سیاه در پوشه Retro ثبت شده‌اند؛ نسخه اجرایی جدید هنوز ساخته و آزمایش نشده است.
