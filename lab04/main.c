/*
 * FreeRTOS Lab #4 - Variant 7 (FIXED)
 * Binary Semaphore Synchronization
 * Fixed: Replaced FromISR with standard API for stability in Simulator
 */

/* --- INCLUDES --- */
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

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "trcRecorder.h"

/* --- HEAP CONFIGURATION --- */
#define mainREGION_1_SIZE     82010
#define mainREGION_2_SIZE     239050
#define mainREGION_3_SIZE     168070

/* --- CONFIGURATION --- */
#define ISR_EMULATION_DELAY_MS   400 

/* --- GLOBALS --- */
SemaphoreHandle_t xBinarySemaphore;

/* --- FUNCTION PROTOTYPES --- */
void vLogger(void *pvParameters);
void vISREmulator(void *pvParameters);

/* System Prototypes */
void vAssertCalled( unsigned long ulLine, const char * const pcFileName );
static void prvInitialiseHeap( void );
/* Інші прототипи хуків можна залишити стандартними */

/* --- TASKS --- */

/* * Task: vISREmulator
 */
void vISREmulator(void *pvParameters) {
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(ISR_EMULATION_DELAY_MS));

        printf("\n[ISR Emulator] Hardware Event Triggered! (Tick: %u)\n", xTaskGetTickCount());
        fflush(stdout); // Примусовий вивід буфера

        
        xSemaphoreGive(xBinarySemaphore);
        
      
    }
}

/* * Task: vLogger
 */
void vLogger(void *pvParameters) {
    for (;;) {
        if (xSemaphoreTake(xBinarySemaphore, portMAX_DELAY) == pdTRUE) {
            
            
            printf("   >>> [Logger] Event Processed successfully at Tick: %u\n", xTaskGetTickCount());
            fflush(stdout);

        } else {
            printf("[Logger] Error receiving semaphore.\n");
        }
    }
}

/* --- MAIN --- */
int main( void )
{
    prvInitialiseHeap();
    vTraceEnable(TRC_START);

    printf("\nStarting Lab 4 (Variant 7: Fixed Loop)...\n");

    xBinarySemaphore = xSemaphoreCreateBinary();

    if (xBinarySemaphore != NULL) {
        /* Logger пріоритет 2, Emulator пріоритет 1 */
        xTaskCreate(vLogger, "Logger", 1024, NULL, 2, NULL);
        xTaskCreate(vISREmulator, "ISREmulator", 1024, NULL, 1, NULL);

        vTaskStartScheduler();
    } else {
        printf("Failed to create semaphore.\n");
    }

    return 0;
}

/* --- STANDARD HOOKS --- */
void vApplicationMallocFailedHook( void ) { vAssertCalled( __LINE__, __FILE__ ); }
void vApplicationIdleHook( void ) { }
void vApplicationStackOverflowHook( TaskHandle_t pxTask, char * pcTaskName ) { (void)pxTask; (void)pcTaskName; vAssertCalled( __LINE__, __FILE__ ); }
void vApplicationTickHook( void ) { }
void vApplicationDaemonTaskStartupHook( void ) { }

/* Allocations Helpers */
static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[ configMINIMAL_STACK_SIZE ];
void vApplicationGetIdleTaskMemory( StaticTask_t ** ppxIdleTaskTCBBuffer, StackType_t ** ppxIdleTaskStackBuffer, configSTACK_DEPTH_TYPE * puxIdleTaskStackSize ) {
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *puxIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

static StaticTask_t xTimerTaskTCB;
static StackType_t uxTimerTaskStack[ configTIMER_TASK_STACK_DEPTH ];
void vApplicationGetTimerTaskMemory( StaticTask_t ** ppxTimerTaskTCBBuffer, StackType_t ** ppxTimerTaskStackBuffer, uint32_t * pulTimerTaskStackSize ) {
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

void vAssertCalled( unsigned long ulLine, const char * const pcFileName ) {
    printf( "ASSERT! Line %ld, file %s\r\n", ulLine, pcFileName );
    __debugbreak();
    for( ;; );
}

static void prvInitialiseHeap( void ) {
    static uint8_t ucHeap[ configTOTAL_HEAP_SIZE ];
    const HeapRegion_t xHeapRegions[] = {
        { ucHeap + 1, mainREGION_1_SIZE },
        { ucHeap + 15 + mainREGION_1_SIZE, mainREGION_2_SIZE },
        { ucHeap + 19 + mainREGION_1_SIZE + mainREGION_2_SIZE, mainREGION_3_SIZE },
        { NULL, 0 }
    };
    vPortDefineHeapRegions( xHeapRegions );
}

/* Trace Recorder Helpers */
static uint32_t ulEntryTime = 0;
void vTraceTimerReset( void ) { ulEntryTime = xTaskGetTickCount(); }
uint32_t uiTraceTimerGetFrequency( void ) { return configTICK_RATE_HZ; }
uint32_t uiTraceTimerGetValue( void ) { return( xTaskGetTickCount() - ulEntryTime ); }