/* Laboratory 4: STM32C031C6 bare metal -> FreeRTOS (Cortex-M0+). */
#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

#include "heliostat_logic.h"
#include "heliostat_devices.h"
#include "platform_io.h"
#include "rtos_perf.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#ifndef LAB4_QUEUE_FLOOD
#define LAB4_QUEUE_FLOOD 0U
#endif
#ifndef LAB4_S3_ENABLE
#define LAB4_S3_ENABLE 1U
#endif
#ifndef LAB4_S3_BLOCK_MS
#define LAB4_S3_BLOCK_MS 150U
#endif

#define LOG_QUEUE_LENGTH     8U
#define BUTTON_PERIOD_TICKS pdMS_TO_TICKS(10U)
#define SENSOR_PERIOD_TICKS pdMS_TO_TICKS(1000U)
#define STRESS_PERIOD_TICKS pdMS_TO_TICKS(5000U)
#define STATS_PERIOD_TICKS  pdMS_TO_TICKS(10000U)

typedef enum { LOG_MODE, LOG_TICK, LOG_BLOCK, LOG_STATS } LogKind;
typedef struct {
    uint32_t a, b, c;
    uint16_t x, y, angle_x, angle_y;
    uint8_t mode;
    uint8_t kind;
} LogRecord;

typedef struct {
    uint32_t n, min, max;
    uint64_t total;
} Stat;

static QueueHandle_t g_logs;
static TaskHandle_t g_button_task, g_sensor_task, g_logger_task;
static TaskHandle_t g_stress_task, g_stats_task;
static volatile uint8_t g_auto = 1U;
static volatile uint32_t g_dropped_logs;
static volatile uint32_t g_last_control_ms;
static volatile uint32_t g_missed;
static Stat g_adc_x, g_adc_y, g_control, g_jitter;
static HeliostatState g_heliostat;

static void stat_add(Stat *s, uint32_t value)
{
    if (s->n == 0U || value < s->min) s->min = value;
    if (value > s->max) s->max = value;
    s->total += value;
    ++s->n;
}

static void log_enqueue(const LogRecord *r)
{
    if (xQueueSend(g_logs, r, 0U) != pdTRUE) ++g_dropped_logs;
}

/* Highest application priority: every 10 ms, even while the stress task runs. */
static void button_task(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    uint8_t previous = device_button_level();
    uint32_t last_press = 0U;
    for (;;)
    {
        vTaskDelayUntil(&last, BUTTON_PERIOD_TICKS);
        const uint32_t now = HAL_GetTick();
        const uint8_t level = device_button_level();
        if (previous != 0U && level == 0U &&
            (now - last_press) >= 200U)
        {
            g_auto = (uint8_t)!g_auto;
            /* Same scope marker as LR3: PA6/D6 changes on MODE handling. */
            HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6);
            last_press = now;
            const LogRecord r = {.kind=LOG_MODE, .mode=g_auto};
            log_enqueue(&r);
        }
        previous = level;
    }
}

/* Periodic sampling. Keep GPIO, ADC, PWM and App business logic from LR3. */
static void sensor_task(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    uint32_t tick = 0U;
    for (;;)
    {
        vTaskDelayUntil(&last, SENSOR_PERIOD_TICKS);
        uint32_t now = HAL_GetTick();
        if (g_last_control_ms != 0U)
        {
            uint32_t delta = now - g_last_control_ms;
            uint32_t jitter = delta > 1000U ? delta - 1000U : 1000U - delta;
            stat_add(&g_jitter, jitter);
            if (delta >= 2000U) g_missed += (delta / 1000U) - 1U;
        }
        g_last_control_ms = now;

        uint32_t ts = rtos_perf_now_us();
        uint16_t x = device_light_read_x();
        stat_add(&g_adc_x, rtos_perf_now_us() - ts);
        ts = rtos_perf_now_us();
        uint16_t y = device_light_read_y();
        stat_add(&g_adc_y, rtos_perf_now_us() - ts);

        ts = rtos_perf_now_us();
        g_heliostat.mode = g_auto ? HELIOSTAT_AUTO : HELIOSTAT_STANDBY;
        heliostat_update(&g_heliostat, x, y);
        if (g_heliostat.mode == HELIOSTAT_AUTO)
            device_servos_set(g_heliostat.pulse_x, g_heliostat.pulse_y);
        stat_add(&g_control, rtos_perf_now_us() - ts);

        LogRecord r = {
            .kind = LOG_TICK, .a = ++tick, .x=g_heliostat.adc_x,
            .y=g_heliostat.adc_y, .angle_x=g_heliostat.angle_x,
            .angle_y=g_heliostat.angle_y,
            .mode = (uint8_t)(g_heliostat.mode == HELIOSTAT_AUTO)
        };
        log_enqueue(&r);
    }
}

/* Preemptible CPU load: this intentionally consumes CPU, never HAL_Delay(). */
static void stress_task(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    uint32_t count = 0U;
    for (;;)
    {
        vTaskDelayUntil(&last, STRESS_PERIOD_TICKS);
#if LAB4_S3_ENABLE
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
        uint32_t start = HAL_GetTick();
        /* Busy wait is intentional for the comparison. Higher-priority
         * button and sensor tasks MUST preempt this lower-priority task. */
        while ((uint32_t)(HAL_GetTick() - start) < LAB4_S3_BLOCK_MS)
        {
            __NOP();
        }
        uint32_t end = HAL_GetTick();
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
        const LogRecord r = {.kind=LOG_BLOCK, .a=++count,
                             .b=start, .c=end};
        log_enqueue(&r);
#if LAB4_QUEUE_FLOOD
        /* Keep the higher-priority logger from draining the queue during
         * this deliberate, bounded overflow test. Queue length is 8 and
         * xQueueSend() uses a zero timeout, so at least 24 of 32 attempts
         * are rejected. Resume normal scheduling immediately afterwards. */
        vTaskSuspendAll();
        for (uint32_t k = 0U; k < 32U; ++k)
        {
            log_enqueue(&r);
        }
        (void)xTaskResumeAll();
#endif
#endif
    }
}

static void stats_task(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;)
    {
        vTaskDelayUntil(&last, STATS_PERIOD_TICKS);
        const LogRecord r = {.kind=LOG_STATS};
        log_enqueue(&r);
    }
}

static void print_stat(const char *name, const Stat *s)
{
    if (s->n == 0U) return;
    char b[144];
    (void)snprintf(b,sizeof b,
        "STAT name=%s n=%lu min_us=%lu avg_us=%lu max_us=%lu\r\n",
        name, (unsigned long)s->n, (unsigned long)s->min,
        (unsigned long)(s->total/s->n), (unsigned long)s->max);
    platform_uart_write(b);
}

static void print_os_stats(void)
{
    /* Caller is the low-priority logger task, never a timing-critical ISR. */
    char b[168];
    Stat sx,sy,sc,sj;
    uint32_t missed, dropped;
    vTaskSuspendAll();
    sx=g_adc_x; sy=g_adc_y; sc=g_control; sj=g_jitter;
    missed=g_missed; dropped=g_dropped_logs;
    (void)xTaskResumeAll();

    platform_uart_write("\r\n=== LAB3 RUNTIME STATS ===\r\n");
    print_stat("adc_x", &sx);
    print_stat("adc_y", &sy);
    print_stat("control", &sc);
    if (sj.n != 0U)
    {
        (void)snprintf(b,sizeof b,
            "JITTER name=control_1s n=%lu min_ms=%lu avg_ms=%lu max_ms=%lu missed=%lu\r\n",
            (unsigned long)sj.n,(unsigned long)sj.min,
            (unsigned long)(sj.total/sj.n),(unsigned long)sj.max,
            (unsigned long)missed);
        platform_uart_write(b);
    }
    (void)snprintf(b,sizeof b,
        "RTOS,HEAP,free=%lu,min_ever_free=%lu,total=%lu,dropped=%lu\r\n",
        (unsigned long)xPortGetFreeHeapSize(),
        (unsigned long)xPortGetMinimumEverFreeHeapSize(),
        (unsigned long)configTOTAL_HEAP_SIZE,
        (unsigned long)dropped);
    platform_uart_write(b);

    /* CPU time and stack high-water marks, including the idle task. */
    TaskStatus_t states[8];
    unsigned long total_runtime = 0UL;
    UBaseType_t n = uxTaskGetSystemState(states, 8U, (configRUN_TIME_COUNTER_TYPE *)&total_runtime);
    for (UBaseType_t i=0; i<n; i++)
    {
        uint32_t pct = total_runtime != 0U ?
            (uint32_t)(((uint64_t)states[i].ulRunTimeCounter * 100U) /
                       (uint32_t)total_runtime) : 0U;
        (void)snprintf(b,sizeof b,
            "RTOS,TASK,name=%s,priority=%lu,cpu_pct=%lu,stack_free_words=%lu\r\n",
            states[i].pcTaskName,
            (unsigned long)states[i].uxCurrentPriority,
            (unsigned long)pct,
            (unsigned long)states[i].usStackHighWaterMark);
        platform_uart_write(b);
    }
    platform_uart_write("=== END LAB3 STATS ===\r\n\r\n");
}

/* Single owner of the blocking UART driver; queue prevents high-priority
 * tasks from waiting for serial output. */
static void logger_task(void *arg)
{
    (void)arg;
    LogRecord r;
    char line[176];
    for (;;)
    {
        if (xQueueReceive(g_logs, &r, portMAX_DELAY) != pdTRUE) continue;
        switch ((LogKind)r.kind)
        {
            case LOG_MODE:
                platform_uart_write(r.mode ? "MODE: AUTO\r\n" : "MODE: STANDBY\r\n");
                break;
            case LOG_TICK:
                (void)snprintf(line,sizeof line,
                  "tick %lu | X=%u Y=%u | angleX=%u angleY=%u | mode=%s\r\n",
                  (unsigned long)r.a, (unsigned)r.x, (unsigned)r.y,
                  (unsigned)r.angle_x, (unsigned)r.angle_y,
                  r.mode ? "AUTO" : "STANDBY");
                platform_uart_write(line);
                break;
            case LOG_BLOCK:
                (void)snprintf(line,sizeof line,
                    "S3,BLOCK,n=%lu,start_ms=%lu,end_ms=%lu,duration_ms=%lu\r\n",
                    (unsigned long)r.a, (unsigned long)r.b,
                    (unsigned long)r.c, (unsigned long)(r.c-r.b));
                platform_uart_write(line);
                break;
            case LOG_STATS:
                print_os_stats();
                break;
            default: break;
        }
    }
}

/* Maintain HAL_GetTick() while FreeRTOS owns SysTick. */
void vApplicationTickHook(void)
{
    HAL_IncTick();
}
void vApplicationMallocFailedHook(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
    __disable_irq();
    for (;;) { __BKPT(0); }
}
void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
    (void)task; (void)name;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
    __disable_irq();
    for (;;) { __BKPT(0); }
}

static void init_probe_gpio(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitTypeDef io = {0};
    io.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    io.Mode = GPIO_MODE_OUTPUT_PP;
    io.Pull = GPIO_NOPULL;
    io.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA,&io);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6|GPIO_PIN_7, GPIO_PIN_RESET);
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};
    osc.OscillatorType=RCC_OSCILLATORTYPE_HSI;
    osc.HSIState=RCC_HSI_ON;
    osc.HSIDiv=RCC_HSI_DIV1;
    osc.HSICalibrationValue=RCC_HSICALIBRATION_DEFAULT;
    if(HAL_RCC_OscConfig(&osc)!=HAL_OK) Error_Handler();
    clk.ClockType=RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1;
    clk.SYSCLKSource=RCC_SYSCLKSOURCE_HSI;
    clk.SYSCLKDivider=RCC_SYSCLK_DIV1;
    clk.AHBCLKDivider=RCC_HCLK_DIV1;
    clk.APB1CLKDivider=RCC_HCLK_DIV1;
    if(HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_1)!=HAL_OK) Error_Handler();
}
void Error_Handler(void)
{
    __disable_irq();
    for (;;) { }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_USART2_UART_Init();
    MX_ADC1_Init();
    MX_TIM3_Init();
    init_probe_gpio();
    rtos_perf_init();

    platform_uart_write("\r\n=== STM32 HELIOSTAT ===\r\n");
    platform_uart_write("System initialization\r\n");
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2) != HAL_OK) Error_Handler();
    heliostat_init(&g_heliostat);
    device_servos_set(g_heliostat.pulse_x,g_heliostat.pulse_y);
    uint8_t oled = device_oled_detect();
    platform_uart_write(oled ? "OLED: FOUND\r\n" : "OLED: NOT FOUND\r\n");

    char test[96];
    platform_uart_write("\r\n=== HELIOSTAT SELF-TEST ===\r\n");
    uint16_t x=device_light_read_x(), y=device_light_read_y();
    (void)snprintf(test,sizeof test,"SELFTEST,ADC_X,SAMPLE,%u\r\n",(unsigned)x);
    platform_uart_write(test);
    (void)snprintf(test,sizeof test,"SELFTEST,ADC_Y,SAMPLE,%u\r\n",(unsigned)y);
    platform_uart_write(test);
    platform_uart_write("SELFTEST,PWM_X,STARTED\r\nSELFTEST,PWM_Y,STARTED\r\n");
    platform_uart_write(oled ? "SELFTEST,OLED,ACK\r\n" : "SELFTEST,OLED,NO_ACK\r\n");
    (void)snprintf(test,sizeof test,"SELFTEST,BUTTON,LEVEL,%u\r\n",(unsigned)device_button_level());
    platform_uart_write(test);
    platform_uart_write("SELFTEST,END\r\n\r\n");
    platform_uart_write("LAB4,OS,FreeRTOS,port=GCC_ARM_CM0,tick_hz=1000\r\n");
#if LAB4_S3_ENABLE
    (void)snprintf(test,sizeof test,
        "LAB3,SCENARIO,S3,blocking=%ums,every=5000ms\r\n",
        (unsigned)LAB4_S3_BLOCK_MS);
    platform_uart_write(test);
#else
    platform_uart_write("LAB3,SCENARIO,BASELINE,blocking=off\r\n");
#endif

    g_logs=xQueueCreate(LOG_QUEUE_LENGTH,sizeof(LogRecord));
    configASSERT(g_logs!=NULL);
    configASSERT(xTaskCreate(button_task,"button",128U,NULL,4U,&g_button_task)==pdPASS);
    configASSERT(xTaskCreate(sensor_task,"sensor",224U,NULL,3U,&g_sensor_task)==pdPASS);
    configASSERT(xTaskCreate(logger_task,"logger",512U,NULL,2U,&g_logger_task)==pdPASS);
    configASSERT(xTaskCreate(stress_task,"stress",128U,NULL,1U,&g_stress_task)==pdPASS);
    configASSERT(xTaskCreate(stats_task,"stats",128U,NULL,1U,&g_stats_task)==pdPASS);
    vTaskStartScheduler();
    Error_Handler();
    return 0;
}
