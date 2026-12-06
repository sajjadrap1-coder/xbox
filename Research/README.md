# Tarasheh Xbox Series Research

**Status / وضعیت: research only — پژوهشی**

## English

This separate research track documents the Xbox Series X|S development environment, offline usability, storage compatibility and reproducible application deployment. It does not claim an offline initial Developer Mode activation method, jailbreak, or bypass.

### Research questions
- Which actions require an internet connection during official initial provisioning?
- After official activation, which local operations remain functional with WAN access disconnected?
- How reliably do authorized UWP packages deploy over a wired local network?
- Which external NTFS media and folder layouts work with each emulator?
- How do Series S and Series X compare in repeatable per-game performance tests?

### Test boundaries
Use only owned or explicitly authorized hardware, documented developer interfaces and lawfully obtained test packages. Do not collect account tokens, activation codes, device secrets or personally identifying logs in the public repository. Do not modify firmware or security settings as part of routine compatibility tests. Obtain explicit owner consent before switching modes or deploying apps. Preserve the recovery path to Retail Mode and review any option to remove developer applications.

### Reproducible test workflow
1. Record model, OS build, official activation status and app version; redact identifying data.
2. Establish baseline using an officially provisioned console and a trusted local UWP test package.
3. Disconnect WAN access while keeping the local network available; compare app launch, file access and local deployment. Restore connectivity if provisioning or recovery requires it.
4. Record results in the test matrix, clearly distinguishing observed outcomes from hypotheses.
5. For performance tests, change one setting at a time; log frame rate, frame time, audio and stability, not just resolution.

**Not implemented:** initial activation without Microsoft's provisioning service. No verified alternative is included.

## فارسی

این بخش مستقل برای تحقیق درباره محیط توسعه Xbox Series X و S، کارکرد آفلاین، سازگاری حافظه و نصب برنامه‌های UWP ایجاد شده است. این پروژه ادعای جیلبریک یا فعال‌سازی اولیه آفلاین ندارد.

### محورهای تحقیق
- تعیین مراحل وابسته به اینترنت در فعال‌سازی رسمی.
- آزمایش امکانات آفلاین پس از فعال‌سازی رسمی و با قطع اینترنت، بدون قطع شبکه محلی.
- بررسی نصب برنامه‌های مجاز از طریق LAN.
- بررسی هارد و فلش NTFS و مسیر بازی‌ها در شبیه‌سازها.
- مقایسه عملکرد Series X و S با آزمون‌های قابل تکرار.

### اصول آزمون
فقط دستگاه تحت مالکیت یا دارای مجوز، رابط‌های مستند و بسته‌های معتبر استفاده شوند. اطلاعات حساب، توکن‌ها، کد فعال‌سازی و شناسه‌های شخصی در مخزن عمومی منتشر نشوند. تغییر حالت کنسول و نصب برنامه با رضایت صریح مالک انجام شود. مسیر بازگشت به Retail Mode حفظ شود و هنگام خروج، گزینه حذف برنامه‌های توسعه بررسی شود.

### روش ثبت نتایج
مدل کنسول، نسخه سیستم‌عامل، وضعیت فعال‌سازی و نسخه برنامه ثبت شود. ابتدا آزمون پایه انجام شود؛ سپس اینترنت قطع ولی LAN برقرار بماند و نتایج اجرا، دسترسی به فایل و نصب محلی مقایسه شوند. در آزمون سرعت، هر بار فقط یک تنظیم تغییر کند. فرضیه‌ها از نتایج واقعی جدا ثبت شوند.

**فعال‌سازی اولیه بدون سرور مایکروسافت هنوز پیاده‌سازی یا تأیید نشده است.**

## References / منابع
- [Microsoft: Developer Mode FAQ](https://learn.microsoft.com/en-us/windows/uwp/xbox-apps/frequently-asked-questions)
- [Microsoft: WinAppDeployCmd](https://learn.microsoft.com/en-us/windows/uwp/packaging/install-universal-windows-apps-with-the-winappdeploycmd-tool)
- [Test matrix / جدول آزمون‌ها](TEST-MATRIX.md)
- [Series tools / ابزارهای نسل جدید](../Series-X-S/README.md)
