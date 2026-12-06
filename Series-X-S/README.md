# Tarasheh Xbox Series X|S — Dev Mode companion (preview)

This is a separate Windows media-preparation helper, not a jailbreak and not an Xbox 360 installer. It creates a non-destructive NTFS folder structure and opens the official deployment workflow. Activate Developer Mode on your own console, enable Device Portal, obtain compatible UWP packages from their developers, and install through the portal with the required dependencies. No automatic app deployment, formatting, permission changes, games, BIOS dumps, or firmware are included. Set app type to Game where the emulator documentation recommends it. External NTFS access permissions and app directory selection may still require setup. Tested for script syntax only; console testing is pending.

- RetroArch: classic consoles and arcade.
- XBSX2: PS2, requiring your own PS2 BIOS.
- PPSSPP: PSP.
- Dolphin: GameCube and Wii.
- Flycast: Dreamcast.
- Xenia: experimental Xbox 360 compatibility, game-specific.
- [Official Microsoft deployment guide](https://learn.microsoft.com/en-us/windows/uwp/packaging/install-universal-windows-apps-with-the-winappdeploycmd-tool)
- [Dev Mode emulator catalog](https://emulationrevival.github.io/xbox-dev-mode/emulators.html)
- [XBSX2 source/releases](https://github.com/XboxEmulationHub/XBSX2/releases)

## فارسی
این ابزار همراه مخصوص Series X و S است و با نصب‌کننده 360 تفاوت دارد. حافظه خارجی NTFS را انتخاب کنید تا پوشه بازی‌ها، BIOS و ذخیره‌ها بدون حذف یا فرمت ساخته شوند. حالت Developer Mode را در کنسول فعال کنید و Device Portal را باز کنید؛ برنامه‌های UWP سازگار را از منابع مجاز دریافت کرده و همراه وابستگی‌هایشان نصب کنید. این نسخه فقط آماده‌سازی پوشه‌ها و دسترسی به راهنمای نصب را خودکار می‌کند؛ نصب مستقیم برنامه روی کنسول، تغییر مجوزهای NTFS و تنظیم مسیر داخل شبیه‌سازها هنوز خودکار نیستند. آزمایش روی دستگاه واقعی لازم است.

## UWP deployment helper / نصب برنامه‌های UWP
Run **Deploy Series Apps.cmd** to inspect a local trusted APPX/MSIX package, select dependency packages, enter the console IPv4 address and optionally pair using the PIN shown by Dev Home. Windows SDK's WinAppDeployCmd is used without bypassing certificate checks; when the SDK is missing use the Device Portal button. SHA-256 here checks file consistency, not publisher trust. Select Game app type in Dev Home for emulators that require it. No actual emulator app package is bundled or deployed in the preview.

فایل Deploy Series Apps.cmd را اجرا کنید. بسته UWP سازگار با Xbox و وابستگی‌هایش را انتخاب کنید؛ معماری، نام، نسخه و هش فایل بررسی می‌شود. آی‌پی کنسول و در صورت نیاز PIN جفت‌سازی را وارد کنید. نصب با ابزار رسمی Windows SDK انجام می‌شود و در صورت نبود SDK، از Device Portal استفاده کنید. هش فایل تضمین اصالت ناشر نیست. هیچ بسته شبیه‌ساز از قبل همراه نسخه پیش‌نمایش قرار نگرفته و اجرای روی کنسول تست نشده است.

### Series performance presets (starting points, not benchmarks)
- Series S: start PS2/GameCube rendering at 1x–2x native; Series X: 2x–3x when stable. Drop resolution if frames are missed. PSP: start at 2x–3x. Keep per-game settings instead of forcing global hacks. Use Mesa Xbox Series builds where available, leave frame skipping off initially, and store ROMs on NTFS USB with the permissions required by each app. Do not copy 360 XEXs or config databases to Series.
- Series S: شروع PS2 و GameCube با وضوح ۱ تا ۲ برابر اصلی؛ Series X با ۲ تا ۳ برابر، در صورت پایداری. PSP با ۲ تا ۳ برابر شروع شود. تنظیمات هر بازی جدا؛ در صورت افت فریم وضوح را کم کنید. این اعداد پیشنهاد اولیه‌اند و تضمین سرعت نیستند.
