# راهنمای اجرای Demo

این walkthrough برای نمایش پروژهٔ ۱ در چند دقیقه آماده شده است.

## ۱. ساخت و اجرای سرویس‌ها

از ریشهٔ مخزن، در ترمینال اول کامپایلر و API را اجرا کنید:

```sh
make -j8
python3 backend/server.py
```

در ترمینال دوم رابط ایستا را اجرا کنید:

```sh
python3 -m http.server 8000 --directory frontend
```

صفحهٔ `http://127.0.0.1:8000` را باز کنید. پس از پایان Demo، هر دو سرور را با `Ctrl+C` متوقف کنید.

## ۲. نمایش مسیر کامپایل در رابط

1. در **Open file**، فایل `examples/hello.mc` را انتخاب کنید.
2. **Compile** را بزنید و نتیجهٔ تحلیل واژگانی، AST، تحلیل معنایی، جدول نمادها، IR و اسمبلی را ببینید.
3. با **Next stage** مراحل را یکی‌یکی اجرا کنید؛ سپس از تب‌ها برای برگشت به خروجی هر مرحله استفاده کنید.
4. از **AST · DOT** خروجی Graphviz و از **Download** خروجی مرحلهٔ انتخاب‌شده را دریافت کنید.
5. فایل `tests/invalid_semantic.mc` را باز کنید و خطای معنایی و محل آن را نشان دهید.

## ۳. نمایش CLI و بهینه‌سازی‌ها

در ترمینال سوم، خروجی‌های موتور مستقل از رابط را نشان دهید:

```sh
./build/minic --tokens examples/hello.mc
./build/minic --ast-dot examples/hello.mc
./build/minic --symbols examples/calls.mc
./build/minic --ir tests/optimizations.mc
./build/minic --asm tests/conversions.mc
```

در IR مربوط به `tests/optimizations.mc` می‌توان حذف هویت‌های جبری و شاخه‌های ثابت را مشاهده کرد. در اسمبلی `tests/conversions.mc`، دستور `ITOF` تبدیل ضمنی `int` به `float` را نشان می‌دهد.

## ۴. اجرای تست‌ها

```sh
./tests/run.sh
python3 tests/test_api.py
```

اسکریپت CLI تعداد برنامه‌های پذیرش و آزمون کوتاه‌مداری را گزارش می‌کند. آزمون API برای اجرای سرویس روی localhost به دسترسی bind محلی نیاز دارد.
