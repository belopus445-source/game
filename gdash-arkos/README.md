# Geometry Dash: перенос оболочки gdash_nx на ArkOS

Это цель для разработчиков, не готовая игра. `build.sh` получает фиксированный коммит `NaGaa95/gdash_nx`, применяет `linux.patch` и собирает `libgdash-platform.a` для AArch64 Linux. В архиве: звуковой выход FMOD PCM → SDL2, пути к ресурсам, настройки, preferences и планировщик сохранений. Исходные библиотеки игры и данные не включены. Проверка настроек выполняется на хосте, не запускает движок.

Сборка: `SDL2_INCLUDE=/путь/к/SDL/include ZIG=/путь/к/zig ./gdash-arkos/build.sh` (Zig 0.13, заголовки SDL 2.0.12, git, cc). Результат в `build/gdash-arkos/`. Следующие блокеры — Linux-реализация загрузки Android ELF и импортов Bionic, совместимость JNI и потоков, контекст GLES и ввод SDL. При интеграции нельзя использовать Switch TLS поверх glibc TLS. Для сквозной проверки нужны файлы из собственной совместимой Android-копии и тестирование на R36S. Эта библиотека не подходит для Subway Surfers.

## Тест загрузки оригинальных Android-библиотек

`runtime/` собирает Linux-программу `gd-load` с Android-линкером и Bionic libc-shim. На ARM64 Linux с clang, CMake, zlib-dev и libGLESv2: `CC=clang CXX=clang++ cmake -S gdash-arkos/runtime -B build/runtime`, затем `cmake --build build/runtime` и `ctest --test-dir build/runtime`. Команда `build/runtime/gd-load --libraries /путь/к/каталогу` загружает FMOD, затем cocos, запускает конструкторы и ищет JNI-экспорты. Используйте только доверенные библиотеки из своей игры. Успех этого теста ещё не означает исправный рендеринг или звук. На ARM64 runner загрузка настоящего FMOD подтверждена; CI испытывает cocos отдельно от рабочего ZIP Shift Lab.

## Запуск оригинала

`gd-load --play <каталог-данных>` инициализирует JNI, добавляет ресурсы в cocos2d, передаёт касания и запускает игровой рендер через SDL/GLES2. В CI режим `--frames` проверяет реальные библиотеки из APK и результат чтения пикселей после 120 кадров. Архив для ArkOS включает оболочку, лаунчер и инструкции, но не игровые данные. Установка — в `package/README.txt`. Тест на ARM64 Linux не заменяет проверку скорости, звука и ввода на физическом R36S.
