/*
 * FreeRTOS Lab #3 - Variant 7
 * Tasks: Producer, Consumer, Monitor
 * Queue Data: Struct {uint8_t ch; uint16_t data;}
 * Monitor Task: Calculates average value
 */

/* --- 1. INCLUDES --- */
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <string.h>
#include <stdint.h> 

/* Visual studio intrinsics */
#include <intrin.h>

#ifdef WIN32_LEAN_AND_MEAN
#include "winsock2.h"
#else
#include <winsock.h>
#endif

/* FreeRTOS kernel includes */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "trcRecorder.h"

/* --- 2. DEFINES & CONSTANTS --- */
#define mainREGION_1_SIZE     82010
#define mainREGION_2_SIZE     239050
#define mainREGION_3_SIZE     168070

/* Lab 3 Settings (Variant 7) */
#define QUEUE_LEN       10      
#define PRODUCER_DELAY  200     
#define CONSUMER_DELAY  100     
#define MONITOR_DELAY   1000    

/* --- 3. DATA STRUCTURES --- */
/* Варіант 7: struct { uint8_t ch; uint16_t data; } */
typedef struct {
    uint8_t ch;
    uint16_t data;
} data_packet_t;

/* --- 4. GLOBAL VARIABLES --- */
QueueHandle_t xQueueData;

/* Глобальні змінні для розрахунку середнього значення Монітором */
volatile uint64_t g_total_sum = 0;
volatile uint32_t g_sample_count = 0;

/* --- 5. FUNCTION PROTOTYPES --- */
void vProducer(void* arg);
void vConsumer(void* arg);
void vMonitor(void* arg);

/* System Prototypes */
void vAssertCalled(unsigned long ulLine, const char* const pcFileName);
static void prvInitialiseHeap(void);
void vApplicationMallocFailedHook(void);
void vApplicationIdleHook(void);
void vApplicationStackOverflowHook(TaskHandle_t pxTask, char* pcTaskName);
void vApplicationTickHook(void);
void vApplicationDaemonTaskStartupHook(void);

/* --- 6. TASKS IMPLEMENTATION --- */

/* Producer: Sends data (Timeout 150ms per Variant 7) */
void vProducer(void* arg) {
    data_packet_t packet;
    packet.ch = 65; // ASCII 'A'
    packet.data = 100;

    for (;;) {
        /* Генеруємо дані */
        packet.ch++;
        if (packet.ch > 90) packet.ch = 65; // Cycle A-Z
        packet.data = (packet.data + 10) % 500; // Генеруємо якесь число для data

        /* Варіант 7: Тайм-аут відправки 150 мс */
        if (xQueueSend(xQueueData, &packet, pdMS_TO_TICKS(150)) == pdPASS) {
            taskENTER_CRITICAL();
            printf("[Producer] Sent ch: '%c', data: %u\n", packet.ch, packet.data);
            taskEXIT_CRITICAL();
        }
        else {
            taskENTER_CRITICAL();
            printf("[Producer] Queue FULL! Timeout (150ms) exceeded.\n");
            taskEXIT_CRITICAL();
        }

        vTaskDelay(pdMS_TO_TICKS(PRODUCER_DELAY));
    }
}

/* Consumer: Receives data (Timeout 500ms per Variant 7) */
void vConsumer(void* arg) {
    data_packet_t receivedPacket;

    for (;;) {
        /* Варіант 7: Тайм-аут прийому 500 мс */
        if (xQueueReceive(xQueueData, &receivedPacket, pdMS_TO_TICKS(500)) == pdPASS) {
            
            taskENTER_CRITICAL();
            /* Оновлюємо глобальні лічильники для Монітора */
            g_total_sum += receivedPacket.data;
            g_sample_count++;
            
            printf("   [Consumer] Received ch: '%c', data: %u (Total processed: %lu)\n",
                receivedPacket.ch, receivedPacket.data, g_sample_count);
            taskEXIT_CRITICAL();
        }
        else {
            taskENTER_CRITICAL();
            printf("   [Consumer] Timeout (500ms) - No data waiting.\n");
            taskEXIT_CRITICAL();
        }

        vTaskDelay(pdMS_TO_TICKS(CONSUMER_DELAY));
    }
}

/* Monitor: Calculates Average Value (Variant 7 Task) */
void vMonitor(void* arg) {
    float average = 0.0f;
    uint32_t count_copy = 0;
    uint64_t sum_copy = 0;

    for (;;) {
        /* Безпечно читаємо глобальні змінні */
        taskENTER_CRITICAL();
        sum_copy = g_total_sum;
        count_copy = g_sample_count;
        taskEXIT_CRITICAL();

        if (count_copy > 0) {
            average = (float)sum_copy / count_copy;
            
            taskENTER_CRITICAL();
            printf("\n====== [Monitor] Average Value: %.2f (Samples: %lu) ======\n\n",
                average, count_copy);
            taskEXIT_CRITICAL();
        }
        else {
            taskENTER_CRITICAL();
            printf("\n====== [Monitor] No data processed yet ======\n\n");
            taskEXIT_CRITICAL();
        }

        vTaskDelay(pdMS_TO_TICKS(MONITOR_DELAY));
    }
}

/* --- 7. MAIN --- */
int main(void)
{
    /* Initialize Heap first */
    prvInitialiseHeap();

    /* Initialize Trace Recorder (Optional) */
    vTraceEnable(TRC_START);

    /* Create Queue for Variant 7 Structure */
    xQueueData = xQueueCreate(QUEUE_LEN, sizeof(data_packet_t));

    if (xQueueData != NULL) {
        printf("\nStarting Lab 3 (Variant 7)...\n");

        /* Create Tasks */
        xTaskCreate(vProducer, "Producer", 1024, NULL, 1, NULL);
        xTaskCreate(vConsumer, "Consumer", 1024, NULL, 1, NULL);
        xTaskCreate(vMonitor, "Monitor", 1024, NULL, 2, NULL); // Monitor has higher prio to print cleanly

        /* Start Scheduler */
        vTaskStartScheduler();
    }
    else {
        printf("Failed to create queue.\n");
    }

    return 0;
}

/* --- 8. HOOKS & HELPERS --- */

void vApplicationMallocFailedHook(void) { vAssertCalled(__LINE__, __FILE__); }
void vApplicationIdleHook(void) {}
void vApplicationStackOverflowHook(TaskHandle_t pxTask, char* pcTaskName) { (void)pxTask; (void)pcTaskName; vAssertCalled(__LINE__, __FILE__); }
void vApplicationTickHook(void) {}
void vApplicationDaemonTaskStartupHook(void) {}

/* Static Allocation Helpers */
static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[configMINIMAL_STACK_SIZE];
void vApplicationGetIdleTaskMemory(StaticTask_t** ppxIdleTaskTCBBuffer, StackType_t** ppxIdleTaskStackBuffer, configSTACK_DEPTH_TYPE* puxIdleTaskStackSize) {
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *puxIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

static StaticTask_t xTimerTaskTCB;
static StackType_t uxTimerTaskStack[configTIMER_TASK_STACK_DEPTH];
void vApplicationGetTimerTaskMemory(StaticTask_t** ppxTimerTaskTCBBuffer, StackType_t** ppxTimerTaskStackBuffer, uint32_t* pulTimerTaskStackSize) {
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

void vAssertCalled(unsigned long ulLine, const char* const pcFileName) {
    printf("ASSERT! Line %ld, file %s\r\n", ulLine, pcFileName);
    __debugbreak();
    for (;; );
}

/* Heap Initialization */
static void prvInitialiseHeap(void) {
    static uint8_t ucHeap[configTOTAL_HEAP_SIZE];
    const HeapRegion_t xHeapRegions[] = {
        { ucHeap + 1, mainREGION_1_SIZE },
        { ucHeap + 15 + mainREGION_1_SIZE, mainREGION_2_SIZE },
        { ucHeap + 19 + mainREGION_1_SIZE + mainREGION_2_SIZE, mainREGION_3_SIZE },
        { NULL, 0 }
    };
    vPortDefineHeapRegions(xHeapRegions);
}

/* Trace Recorder Timers */
static uint32_t ulEntryTime = 0;
void vTraceTimerReset(void) { ulEntryTime = xTaskGetTickCount(); }
uint32_t uiTraceTimerGetFrequency(void) { return configTICK_RATE_HZ; }
uint32_t uiTraceTimerGetValue(void) { return(xTaskGetTickCount() - ulEntryTime); }