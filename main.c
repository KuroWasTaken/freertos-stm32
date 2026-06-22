/* main.c — Architecture FreeRTOS bare-metal sur STM32
 * Quentin Jallais · 2026
 * Compilé avec STM32CubeIDE · HAL layer STM32F4 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "stm32f4xx_hal.h"
#include <stdio.h>

/* ── Handles partagés ─────────────────────────────────────── */
QueueHandle_t   xSensorQueue;
SemaphoreHandle_t xUartMutex;

/* ── Prototypes ───────────────────────────────────────────── */
void vSensorTask  (void *pvParameters);
void vProcessTask (void *pvParameters);
void vDisplayTask (void *pvParameters);

/* ── Point d'entrée ───────────────────────────────────────── */
int main(void)
{
    HAL_Init();
    SystemClock_Config();   /* configuré par CubeMX */
    MX_USART2_UART_Init();

    /* File de 10 mesures (uint32_t) entre Sensor → Process */
    xSensorQueue = xQueueCreate(10, sizeof(uint32_t));
    /* Mutex pour accès UART partagé */
    xUartMutex   = xSemaphoreCreateMutex();

    xTaskCreate(vSensorTask,  "SENSOR",  256, NULL, 3, NULL); /* haute prio */
    xTaskCreate(vProcessTask, "PROCESS", 256, NULL, 2, NULL);
    xTaskCreate(vDisplayTask, "DISPLAY", 256, NULL, 1, NULL); /* basse prio */

    vTaskStartScheduler();  /* ne revient jamais */
    while (1) {}
}

/* sensor_task.c — Acquisition capteur (température simulée ADC)
 * Priorité HAUTE — tourne toutes les 50 ms */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "stm32f4xx_hal.h"

extern QueueHandle_t xSensorQueue;

/* Simule une lecture ADC 12 bits (remplacer par HAL_ADC_GetValue) */
static uint32_t read_sensor(void)
{
    return (HAL_GetTick() % 4096);   /* valeur fictive pour test */
}

void vSensorTask(void *pvParameters)
{
    uint32_t raw;
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        raw = read_sensor();

        /* Envoi non-bloquant : si la queue est pleine, on abandonne
           cette mesure plutôt que de bloquer la tâche haute priorité */
        xQueueSendToBack(xSensorQueue, &raw, 0);

        /* Période exacte de 50 ms indépendante du temps d'exécution */
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(50));
    }
}

/* process_task.c — Traitement des données capteur
 * Priorité MOYENNE — calcul moyenne glissante sur 8 échantillons */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdint.h>

extern QueueHandle_t xSensorQueue;

#define WINDOW_SIZE 8

/* Variable partagée avec display_task — protégée par mutex dans display */
volatile uint32_t g_average = 0;

void vProcessTask(void *pvParameters)
{
    uint32_t raw;
    uint32_t buffer[WINDOW_SIZE] = {0};
    uint8_t  idx   = 0;
    uint32_t sum   = 0;

    for (;;)
    {
        /* Bloque jusqu'à réception d'une mesure (max 200 ms timeout) */
        if (xQueueReceive(xSensorQueue, &raw, pdMS_TO_TICKS(200)) == pdTRUE)
        {
            sum -= buffer[idx];
            buffer[idx] = raw;
            sum += raw;
            idx = (idx + 1) % WINDOW_SIZE;

            g_average = sum / WINDOW_SIZE;
        }
    }
}
/* display_task.c — Affichage UART toutes les 500 ms
 * Priorité BASSE — protège l'UART avec le Mutex */

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "stm32f4xx_hal.h"
#include <stdio.h>
#include <string.h>

extern SemaphoreHandle_t xUartMutex;
extern volatile uint32_t g_average;
extern UART_HandleTypeDef huart2;

void vDisplayTask(void *pvParameters)
{
    char buf[64];
    TickType_t xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        /* Acquisition Mutex — timeout 100 ms */
        if (xSemaphoreTake(xUartMutex, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            int len = snprintf(buf, sizeof(buf), "[DISPLAY] avg=%lu\r\n", g_average);
            HAL_UART_Transmit(&huart2, (uint8_t *)buf, len, HAL_MAX_DELAY);
            xSemaphoreGive(xUartMutex);
        }

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(500));
    }
}

/* sync.c — Déclaration des objets de synchronisation partagés
 * Inclure sync.h dans chaque tâche qui en a besoin */

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

QueueHandle_t    xSensorQueue = NULL;
SemaphoreHandle_t xUartMutex = NULL;
