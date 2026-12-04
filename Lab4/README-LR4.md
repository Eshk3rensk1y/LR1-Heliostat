# ЛР4 — мінімальна інструкція запуску

## Підготовлено

Новий FreeRTOS-код у `Lab4/`, без зміни файлів ЛР3 `Core/Src/main.c`, `App/`, `Devices/`, `Platform/`. Вихідна схема `diagram.json` із D5/D6/D7 збережена. Окрема збірка FreeRTOS розміщується в `build/lab4` і вказана у `wokwi.toml`. Методика: FreeRTOS V11.3.3; Cortex-M0+ порт GCC/ARM_CM0. Часові метрики — симуляційні.

### Твої дії (Windows PowerShell)

1. Відкрий VS Code і термінал у корені репозиторію. Перевір гілку `git branch --show-current`. Бажана: `feat/lab4-freertos` (створюється від `main`, на якому вже завершена ЛР3).
2. Розпакуй цей проєкт **поверх існуючої папки**, не видаляючи `.git` і власні файли.
3. Перший запуск: `powershell -ExecutionPolicy Bypass -File Lab4/tools/run_lab4.ps1` (або двічі натисни `Lab4/START_LAB4.bat`). Скрипт завантажить і скопіює офіційне FreeRTOS з зафіксованого тегу, побудує RTOS-прошивку в Docker, виконає host-тести ЛР2–ЛР3 та виведе Flash/RAM. Вимагає інтернет для GitHub на ПК.
4. Запусти **Wokwi: Start Simulator**. Потрібні рядки `LAB4,OS,FreeRTOS`, `SELFTEST`, `MODE: ...`, `S3,BLOCK`, `RTOS,TASK`, `RTOS,HEAP`, `JITTER`.
5. Скопіюй UART (10–25 с) у `docs/metrics/lab4-s3.log` і зроби скриншот із `RTOS,TASK` та `RTOS,HEAP`.
6. Для точної демонстрації MODE під навантаженням: `powershell -ExecutionPolicy Bypass -File Lab4/tools/experiment.ps1 mode3000`; Wokwi Restart; затисни MODE при D7=1, дочекайся D6; зупини симуляцію. Збережи `wokwi.vcd` до `docs/captures/lab4-mode-latency-3000ms.vcd`, зроби скриншот PulseView курсорів до `docs/captures/lab4-mode-latency-3000ms.png`.
7. Віднови стандартний сценарій: `powershell -ExecutionPolicy Bypass -File Lab4/tools/experiment.ps1 normal`.
8. Сценарії S1/S2 без блокування: `powershell -ExecutionPolicy Bypass -File Lab4/tools/experiment.ps1 baseline`; записати S1 (не рухати потенціометри) та S2 (рухати почергово). Після цього повернути normal.
9. Перевірка відмов: `powershell -ExecutionPolicy Bypass -File Lab4/tools/experiment.ps1 queue-flood` — зростає `RTOS,HEAP dropped`; `heap-fail` — застосунок зупиняється і PA7/D7 залишається high (без інтерпретації неперевіреного результату як факту). Поверни normal.
10. Коміт/PR тільки після успішного запуску: `git add Lab4 docs firmware/Middlewares/FreeRTOS-Kernel Makefile wokwi.toml; git commit -m "feat: implement lab4 FreeRTOS heliostat"; git push -u origin feat/lab4-freertos`. Створи PR → `main`, перевір CI, merge і `git tag lab4` після merge.

## Що сфотографувати для звіту (4 зображення)

1. **Wokwi:** плата, потенціометри, серво, OLED, сигнали аналізатора.
2. **UART FreeRTOS:** SELFTEST + `LAB4,OS...` + `RTOS,TASK` і `RTOS,HEAP`.
3. **PulseView:** D5 натиснуто під час D7=1, фронт D6 раніше завершення D7; курсори ΔT.
4. **Збірка:** `make lab4-build` з `arm-none-eabi-size` або `make lab4-memory`.

## Обмеження, які треба чесно зазначити

- Ядро FreeRTOS завантажується скриптом із GitHub на твоєму ПК — у підготовленому ZIP його вихідних файлів **немає** через відсутність зовнішнього завантаження в середовищі підготовки.
- **Збірка ARM і запуск Wokwi не виконувалися тут.** Якщо виникнуть помилки, надішли їх текст. Не стверджуй, що наявні результати FreeRTOS, доки не отримаєш реальні логи.
- S1/S2/S3, heap, stack, CPU%, вартість контексту та відмови потребують вимірювань. Файл `docs/lab4-report.md` — готовий структурований текст і база, але без вигаданих результатів.
