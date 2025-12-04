/*
 * FreeRTOS Lab #5 - Variant 7
 * Topic: Direct-to-Task Notifications & Software Timers
 * Scenario: Simulated System Watchdog
 *
 * Tasks:
 * 1. MainTask: Simulates generic system workload.
 * 2. WatchdogKickTask: Periodically sends "kicks" to confirm system is alive.
 * 3. WatchdogHandlerTask: Monitors kicks and handles Timeouts (freezes).
 *
 * Timers:
 * 1. Periodic Timer: Triggers the WatchdogKickTask to perform a check.
 * 2. One-Shot Timer: The actual Watchdog. Starts/Resets on kick. 
 * If it expires => System is frozen.
 */

#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

/* Windows specific includes for FreeRTOS simulator */
#include <intrin.h>
#ifdef WIN32_LEAN_AND_MEAN
  #include "winsock2.h"
#else
  #include "winsock.h"
#endif

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "semphr.h"
#include "trcRecorder.h"

#define mainREGION_1_SIZE      82010
#define mainREGION_2_SIZE      239050
#define mainREGION_3_SIZE      168070

/* --- CONFIGURATION --- */
#define KICK_PERIOD_MS         500      // How often we kick the watchdog (Normal operation)
#define WATCHDOG_TIMEOUT_MS    2000     // If no kick in 2s => TIMEOUT
#define SIMULATE_HANG_CHANCE   20       // 20% chance to simulate a system freeze

/* Magic value to signal Timeout in notification */
#define NOTIFY_TIMEOUT_VAL     0xFFFFFFFF 

/* --- GLOBALS (HANDLES) --- */
TaskHandle_t xMainHandle = NULL;
TaskHandle_t xKickHandle = NULL;
TaskHandle_t xHandlerHandle = NULL;

TimerHandle_t xPeriodicTimer = NULL;
TimerHandle_t xTimeoutTimer = NULL;

/* --- FUNCTION PROTOTYPES --- */
void vMainTask(void *pvParameters);
void vWatchdogKickTask(void *pvParameters);
void vWatchdogHandlerTask(void *pvParameters);

void vPeriodicTimerCallback(TimerHandle_t xTimer);
void vTimeoutTimerCallback(TimerHandle_t xTimer);

static void prvInitialiseHeap( void );
void vAssertCalled( unsigned long ulLine, const char * const pcFileName );

/* --- TIMER CALLBACKS --- */

/* 1. Periodic Timer Callback: Wakes up the KickTask to prove life */
void vPeriodicTimerCallback(TimerHandle_t xTimer) {
    /* Wake up the kicker */
    xTaskNotifyGive(xKickHandle);
}

/* 2. One-Shot Timer Callback: Fires ONLY if system hung (timeout reached) */
void vTimeoutTimerCallback(TimerHandle_t xTimer) {
    /* Send specific value to Handler indicating TIMEOUT/RESET needed */
    xTaskNotify(xHandlerHandle, NOTIFY_TIMEOUT_VAL, eSetValueWithOverwrite);
}

/* --- TASKS --- */

/* MainTask: Just simulates some work */
void vMainTask(void *pvParameters) {
    for (;;) {
        /* Simulate "Working" logic */
        // printf("[MainTask] Doing heavy calculations...\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* WatchdogKickTask: Confirms system is alive */
void vWatchdogKickTask(void *pvParameters) {
    for (;;) {
        /* Wait for the Periodic Timer to tell us it's time to kick */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* SIMULATION OF FREEZE logic:
           Randomly decide to "hang" to test the Watchdog Timer */
        int chance = rand() % 100;
        
        if (chance < SIMULATE_HANG_CHANCE) {
            printf("\n[KickTask] >>> SIMULATING SYSTEM FREEZE... (No kick sent)\n");
            printf("[KickTask] >>> Waiting for Watchdog Timeout...\n");
            
            /* Delay longer than WATCHDOG_TIMEOUT_MS to force a timeout */
            vTaskDelay(pdMS_TO_TICKS(WATCHDOG_TIMEOUT_MS + 500));
        }
        else {
            /* NORMAL BEHAVIOR */
            printf("[KickTask] System Alive. Kicking Watchdog.\n");

            /* 1. Notify Handler (Increment counter) - "I am alive" */
            xTaskNotifyGive(xHandlerHandle);

            /* 2. RESET the One-Shot Watchdog Timer 
               This prevents vTimeoutTimerCallback from firing */
            xTimerReset(xTimeoutTimer, 0);
        }
    }
}

/* WatchdogHandlerTask: Monitors kicks and handles crashes */
void vWatchdogHandlerTask(void *pvParameters) {
    uint32_t ulNotificationValue;
    uint32_t ulTotalKicks = 0;

    for (;;) {
        /* Wait for notification. 
           We use ulTaskNotifyTake to read value. 
           If it's a normal kick, value increases (accumulates if multiple).
           If it's a Timeout, we overwrote it to NOTIFY_TIMEOUT_VAL. */
           
        /* Note: xTaskNotifyGive increments. xTaskNotify with Overwrite sets value. */
        if (xTaskNotifyWait(0, 0, &ulNotificationValue, portMAX_DELAY) == pdTRUE) {
            
            /* Check if this is the Error Signal from Timer Callback */
            if (ulNotificationValue == NOTIFY_TIMEOUT_VAL) {
                printf("\n!!! [Handler] ALARM: WATCHDOG TIMEOUT DETECTED !!!\n");
                printf("!!! [Handler] System simulated RESET. Kicks before crash: %u\n\n", ulTotalKicks);
                
                /* Reset stats after 'reboot' */
                ulTotalKicks = 0;
            }
            else {
                /* Normal Kick received. The notification value holds the increment 
                   (usually 1, but could be more if we missed a cycle) */
                
                /* FreeRTOS notification counter behavior: 
                   Since we used xTaskNotifyWait, we read the value. 
                   Wait, xTaskNotifyGive increments. 
                   Let's assume normal operation increments by 1.
                   However, since we used xTaskNotifyWait without clearing bits on entry,
                   we just read the value sent. 
                   
                   Correction for Variant 7 logic: 
                   "KickTask sends xTaskNotifyGive... Handler uses ulTaskNotifyTake as counter"
                   If we mix Give (increment) and Overwrite (timeout), we need careful handling.
                   
                   Let's simply check if the value is huge (Timeout) or small (Kicks).
                */
                
                if (ulNotificationValue == NOTIFY_TIMEOUT_VAL) {
                     /* Handled above, but double check logic flow */
                } else {
                     /* Increment local counter */
                     ulTotalKicks++;
                     /* Clear the notification state for next simplified wait if needed, 
                        or just loop. Since we used xTaskNotifyWait, the value is consumed 
                        based on the 2nd parameter (ulBitsToClearOnExit). 
                        Let's clear everything to keep it clean. */
                     
                     printf("    [Handler] Kick received. Total Kicks: %u\n", ulTotalKicks);
                }
            }
            
            /* Reset notification value to 0 for next iteration */
            xTaskNotifyStateClear(xHandlerHandle);
        }
    }
}

/* --- MAIN --- */
int main(void) {
    prvInitialiseHeap();
    vTraceEnable(TRC_START);
    
    /* Seed random generator */
    srand(time(NULL)); 

    printf("--- Lab 5 Variant 7: Simulated Watchdog ---\n");
    printf("--- Kick Period: %dms | Timeout: %dms ---\n", KICK_PERIOD_MS, WATCHDOG_TIMEOUT_MS);

    /* 1. Create Tasks */
    /* Main Task (Simulation) */
    xTaskCreate(vMainTask, "Main", 1024, NULL, 1, &xMainHandle);
    
    /* Watchdog Kick Task (The Kicker) */
    xTaskCreate(vWatchdogKickTask, "Kicker", 1024, NULL, 3, &xKickHandle); 
    
    /* Watchdog Handler Task (The Monitor) */
    xTaskCreate(vWatchdogHandlerTask, "Handler", 1024, NULL, 2, &xHandlerHandle);

    /* 2. Create Software Timers */
    
    /* Periodic Timer: Wakes up Kicker */
    xPeriodicTimer = xTimerCreate("KickTimer", 
                                  pdMS_TO_TICKS(KICK_PERIOD_MS), 
                                  pdTRUE,  // Auto-reload
                                  (void*)0, 
                                  vPeriodicTimerCallback);

    /* One-Shot Timer: The Watchdog Timeout */
    xTimeoutTimer = xTimerCreate("WDTTimer", 
                                 pdMS_TO_TICKS(WATCHDOG_TIMEOUT_MS), 
                                 pdFALSE, // One-shot (must be reset manually)
                                 (void*)1, 
                                 vTimeoutTimerCallback);

    if ((xPeriodicTimer != NULL) && (xTimeoutTimer != NULL)) {
        /* Start timers */
        xTimerStart(xPeriodicTimer, 0);
        
        /* Start Watchdog initially */
        xTimerStart(xTimeoutTimer, 0);

        vTaskStartScheduler();
    }
    else {
        printf("Failed to create timers.\n");
    }

    for (;;);
    return 0;
}

/* --- HOOKS & SYSTEM FUNCTIONS --- */
static uint32_t ulEntryTime = 0;

void vTraceTimerReset( void ) {
    ulEntryTime = xTaskGetTickCount();
}

uint32_t uiTraceTimerGetFrequency( void ) {
    return configTICK_RATE_HZ;
}

uint32_t uiTraceTimerGetValue( void ) {
    return( xTaskGetTickCount() - ulEntryTime );
}

static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[ configMINIMAL_STACK_SIZE ];

void vApplicationGetIdleTaskMemory( StaticTask_t ** ppxIdleTaskTCBBuffer, 
                                    StackType_t ** ppxIdleTaskStackBuffer,
                                    configSTACK_DEPTH_TYPE * puxIdleTaskStackSize ) {
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *puxIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

static StaticTask_t xTimerTaskTCB;
static StackType_t uxTimerTaskStack[ configTIMER_TASK_STACK_DEPTH ];

void vApplicationGetTimerTaskMemory( StaticTask_t ** ppxTimerTaskTCBBuffer, 
                                     StackType_t ** ppxTimerTaskStackBuffer,
                                     uint32_t * pulTimerTaskStackSize ) {
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

void vApplicationDaemonTaskStartupHook( void ) { }
void vApplicationIdleHook( void ) { }
void vApplicationTickHook( void ) { }

void vApplicationMallocFailedHook( void ) { 
    vAssertCalled( __LINE__, __FILE__ ); 
}

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char * pcTaskName ) { 
    (void)pxTask; (void)pcTaskName; 
    vAssertCalled( __LINE__, __FILE__ ); 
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