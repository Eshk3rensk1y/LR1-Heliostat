# ЛР4 — архітектура FreeRTOS для STM32 Heliostat

**Плата:** NUCLEO-C031C6 / STM32C031C6, Cortex-M0+, 32 KiB Flash, 12 KiB RAM.  
**FreeRTOS:** V11.3.3, офіційне ядро `FreeRTOS/FreeRTOS-Kernel`, GCC/ARM_CM0; точний коміт міститься у `firmware/Middlewares/FreeRTOS-Kernel/KERNEL_VERSION.txt` після інсталяції.  
**Збірка:** `make lab4-build`; прошивка ЛР3 не змінена в тегу `lab3`.

## Поділ на задачі

| Задача | Пріоритет | Період / подія | Стек, слів (4 Б) | Призначення |
|---|---:|---|---:|---|
| `button` | 4 | кожні 10 мс | 128 | MODE, debounce 200 мс, PA6/D6 |
| `sensor` | 3 | кожні 1000 мс | 224 | ADC X/Y, App-логіка, PWM |
| `logger` | 2 | повідомлення з черги | 512 | єдиний власник UART, статистика ОС |
| `stress` | 1 | кожні 5000 мс | 128 | штучна CPU-bound операція 150 мс, PA7/D7 |
| `stats` | 1 | кожні 10000 мс | 128 | пробудження і запит діагностики |
| `IDLE` | 0 | коли немає готових задач | 128 | системна задача планувальника |

Обсяг стека задач налаштувано як початкову оцінку; достатність потрібно підтвердити `stack_free_words` у Wokwi. `logger` має найбільший стек через `snprintf` і системну діагностику.

## Взаємодія та дані

```text
  PA8 MODE ──[button / priority 4]──(LOG_MODE)──┐
                                                │
  ADC PA0/PA1 ──[sensor / priority 3]──(tick)───┤
     └── App heliostat_logic ── TIM3 PWM        │
                                                ▼
  [stress / priority 1]──(S3,BLOCK)─────> FreeRTOS queue (8 records)
                                                │
  [stats / priority 1]────(LOG_STATS)────────────┤
                                                ▼
                                          [logger / priority 2]
                                                │
                                             UART PA2
```

Кнопка міняє лише атомарний 8-бітний прапорець режиму і PA6, не виконує блокувального UART. `sensor` єдиний змінює `HeliostatState` і регістри PWM. Черга передає **копії структур**, втрати рахуються лічильником `dropped`. Отже довга `stress`-задача може бути витіснена `button` або `sensor`, а UART не блокує їх безпосередньо.

## Конфігурація ядра

- `configUSE_PREEMPTION=1`, `configUSE_TIME_SLICING=1`.
- `configTICK_RATE_HZ=1000` (1 мс); тестова конфігурація: 100 Гц.
- `configMAX_PRIORITIES=5`, `configTOTAL_HEAP_SIZE=7168` байт (heap_4).
- `configCHECK_FOR_STACK_OVERFLOW=2`, `configUSE_MALLOC_FAILED_HOOK=1`.
- `configGENERATE_RUN_TIME_STATS=1`, `configUSE_TRACE_FACILITY=1`.
- TIM14: 1 MHz із програмним обліком переповнень, лічильник run-time stats; не DWT, як у прикладі Cortex-M4.
- FreeRTOS володіє SysTick; `vApplicationTickHook()` викликає `HAL_IncTick()`, тому HAL timeout-и зберігають часову базу. На довгі блокування в задачах `HAL_Delay` не використовується.
- Переривання FreeRTOS SVC/PendSV/SysTick беруться з порту ARM_CM0. `TIM14_IRQHandler` лише подовжує лічильник, не викликаючи API FreeRTOS.
- Високопріоритетна кнопка опитується кожні 10 мс (не EXTI), а її реакція на D6 фіксується логічним аналізатором. D5 — фізичний стан PA8, D7 — тривала операція.

**Обмеження:** цифри FreeRTOS щодо швидкодії, Flash/RAM, стека й heap необхідно отримати в Wokwi після збірки. Не слід підставляти замість них результати ЛР3.
