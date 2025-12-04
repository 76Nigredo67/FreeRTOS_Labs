/*
 * FreeRTOS Lab #6 - Variant 7: File Processing Pipeline
 * FIXED: Trace Recorder Initialization & Heap Alignment
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#include "FreeRTOS.h"
#include "task.h"
#include "stream_buffer.h"
#include "message_buffer.h"
#include "event_groups.h"

/* --- CONFIGURATION --- */
#define STREAM_BUFFER_SIZE_BYTES    100      
#define MESSAGE_BUFFER_SIZE_BYTES   100      

/* Event Group Bits */
#define EVT_FILE_READING            (1 << 0)
#define EVT_PROCESS_DONE            (1 << 1)
#define EVT_TIMEOUT                 (1 << 2)

/* Task Priorities */
#define PRIO_READER                 (tskIDLE_PRIORITY + 2)
#define PRIO_PROCESSOR              (tskIDLE_PRIORITY + 1)
#define PRIO_SUPERVISOR             (tskIDLE_PRIORITY + 2)

/* --- HANDLES --- */
static StreamBufferHandle_t xFileStreamBuf = NULL;
static MessageBufferHandle_t xResultMsgBuf = NULL;
static EventGroupHandle_t xSystemEvents = NULL;

/* --- MOCK FILE DATA --- */
const uint8_t demoFile[] = "This is a text file content for Lab 6 Variant 7. "
                           "We need to calculate the checksum of these bytes.";
#define FILE_SIZE sizeof(demoFile)

/* --- HELPER FUNCTIONS --- */
static void prvInitialiseHeap(void);

/* --- TASKS --- */

void vFileReaderTask(void *pvParameters) {
    size_t bytesSentTotal = 0;
    size_t chunkSize;
    size_t bytesToSend;
    
    printf("[Reader] Start reading file (Size: %d bytes)...\n", (int)FILE_SIZE);

    xEventGroupSetBits(xSystemEvents, EVT_FILE_READING);

    while (bytesSentTotal < FILE_SIZE) {
        vTaskDelay(pdMS_TO_TICKS(150)); 

        chunkSize = 1 + (rand() % 10);
        if ((bytesSentTotal + chunkSize) > FILE_SIZE) {
            chunkSize = FILE_SIZE - bytesSentTotal;
        }

        bytesToSend = xStreamBufferSend(xFileStreamBuf, 
                                        &demoFile[bytesSentTotal], 
                                        chunkSize, 
                                        pdMS_TO_TICKS(100));

        if (bytesToSend > 0) {
            bytesSentTotal += bytesToSend;
            printf("[Reader] Sent chunk: %d bytes (Total: %d/%d)\n", 
                   (int)bytesToSend, (int)bytesSentTotal, (int)FILE_SIZE);
            xEventGroupSetBits(xSystemEvents, EVT_FILE_READING);
        } else {
            printf("[Reader] Buffer Full! Waiting...\n");
        }
    }

    printf("[Reader] File reading complete.\n");
    vTaskSuspend(NULL); 
}

void vStreamProcessorTask(void *pvParameters) {
    uint8_t rxBuffer[20]; 
    size_t xReceivedBytes;
    uint32_t checksum = 0; 
    uint32_t totalProcessed = 0;
    char resultMsg[128];

    for (;;) {
        xReceivedBytes = xStreamBufferReceive(xFileStreamBuf, 
                                              rxBuffer, 
                                              sizeof(rxBuffer), 
                                              pdMS_TO_TICKS(1000));

        if (xReceivedBytes > 0) {
            for (size_t i = 0; i < xReceivedBytes; i++) {
                checksum += rxBuffer[i];
            }
            totalProcessed += xReceivedBytes;
            xEventGroupSetBits(xSystemEvents, EVT_FILE_READING);
            
        } else {
            if (totalProcessed > 0) {
                printf("[Processor] Data stream ended. Calculating result...\n");
                sprintf(resultMsg, "RESULT: Processed %d bytes, Checksum = 0x%08X", 
                        (int)totalProcessed, (unsigned int)checksum);
                
                xMessageBufferSend(xResultMsgBuf, resultMsg, strlen(resultMsg) + 1, pdMS_TO_TICKS(100));
                
                xEventGroupClearBits(xSystemEvents, EVT_FILE_READING);
                xEventGroupSetBits(xSystemEvents, EVT_PROCESS_DONE);
                
                checksum = 0;
                totalProcessed = 0;
            } else {
                 xEventGroupSetBits(xSystemEvents, EVT_TIMEOUT);
            }
        }
    }
}

void vSupervisorTask(void *pvParameters) {
    char msgBuffer[128];
    size_t msgLen;
    EventBits_t uxBits;

    for (;;) {
        uxBits = xEventGroupGetBits(xSystemEvents);
        
        if (uxBits & EVT_TIMEOUT) {
            printf("[Supervisor] ALERT: Process Timeout / No Data!\n");
            xEventGroupClearBits(xSystemEvents, EVT_TIMEOUT);
        }

        msgLen = xMessageBufferReceive(xResultMsgBuf, 
                                       msgBuffer, 
                                       sizeof(msgBuffer), 
                                       pdMS_TO_TICKS(200));

        if (msgLen > 0) {
            printf("\n--- [Supervisor] REPORT RECEIVED ---\n");
            printf("%s\n", msgBuffer);
            printf("------------------------------------\n");
            
            if (uxBits & EVT_PROCESS_DONE) {
                printf("[Supervisor] Status: SUCCESS (Done bit set)\n");
                xEventGroupClearBits(xSystemEvents, EVT_PROCESS_DONE);
            }
        }
    }
}

/* --- MAIN FUNCTION --- */
int main(void) {
    BaseType_t xStatus;

    /* 1. Initialize Heap Memory FIRST */
    prvInitialiseHeap();

    /* 2. Initialize Trace Recorder SECOND (CRITICAL FIX) */
    /* This must be called BEFORE creating any queues/tasks/semaphores */
    vTraceEnable(TRC_START); 
    
    printf("\nStarting Lab 6 (Variant 7: File Processing)...\n");

    /* 3. Create IPC Objects */
    xFileStreamBuf = xStreamBufferCreate(STREAM_BUFFER_SIZE_BYTES, 1);
    xResultMsgBuf = xMessageBufferCreate(MESSAGE_BUFFER_SIZE_BYTES);
    xSystemEvents = xEventGroupCreate();

    if (xFileStreamBuf == NULL || xResultMsgBuf == NULL || xSystemEvents == NULL) {
        printf("CRITICAL ERROR: Failed to allocate IPC objects.\n");
        for(;;);
    }

    /* 4. Create Tasks */
    xStatus = xTaskCreate(vFileReaderTask, "Reader", 1024, NULL, PRIO_READER, NULL);
    if(xStatus != pdPASS) { printf("Error creating Reader Task\n"); }

    xStatus = xTaskCreate(vStreamProcessorTask, "Processor", 1024, NULL, PRIO_PROCESSOR, NULL);
    if(xStatus != pdPASS) { printf("Error creating Processor Task\n"); }

    xStatus = xTaskCreate(vSupervisorTask, "Supervisor", 1024, NULL, PRIO_SUPERVISOR, NULL);
    if(xStatus != pdPASS) { printf("Error creating Supervisor Task\n"); }

    /* 5. Start Scheduler */
    printf("Starting Scheduler...\n");
    vTaskStartScheduler();

    for(;;);
    return 0;
}

/* --- REQUIRED HOOKS --- */
void vAssertCalled(unsigned long ulLine, const char* const pcFileName) {
    printf("ASSERT! Line %ld, file %s\r\n", ulLine, pcFileName);
    for (;; );
}
void vApplicationMallocFailedHook(void) { vAssertCalled(__LINE__, __FILE__); }
void vApplicationIdleHook(void) {}
void vApplicationStackOverflowHook(TaskHandle_t pxTask, char* pcTaskName) { 
    (void)pxTask; (void)pcTaskName; vAssertCalled(__LINE__, __FILE__); 
}
void vApplicationTickHook(void) {}
void vApplicationDaemonTaskStartupHook(void) {}

/* Static allocation buffers for Idle/Timer tasks */
static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[configMINIMAL_STACK_SIZE];
void vApplicationGetIdleTaskMemory(StaticTask_t** ppxIdleTaskTCBBuffer, StackType_t** ppxIdleTaskStackBuffer, uint32_t* pulIdleTaskStackSize) {
    *ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
    *ppxIdleTaskStackBuffer = uxIdleTaskStack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

static StaticTask_t xTimerTaskTCB;
StackType_t uxTimerTaskStack[configTIMER_TASK_STACK_DEPTH];
void vApplicationGetTimerTaskMemory(StaticTask_t** ppxTimerTaskTCBBuffer, StackType_t** ppxTimerTaskStackBuffer, uint32_t* pulTimerTaskStackSize) {
    *ppxTimerTaskTCBBuffer = &xTimerTaskTCB;
    *ppxTimerTaskStackBuffer = uxTimerTaskStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}

/* Heap Initialization */
static void prvInitialiseHeap(void) {
    static uint64_t ucHeap_Aligned[configTOTAL_HEAP_SIZE / 8];
    const HeapRegion_t xHeapRegions[] = {
        { (uint8_t *)ucHeap_Aligned, configTOTAL_HEAP_SIZE },
        { NULL, 0 }
    };
    vPortDefineHeapRegions(xHeapRegions);
}

/* Trace hooks */
static uint32_t ulEntryTime = 0;
void vTraceTimerReset(void) { ulEntryTime = xTaskGetTickCount(); }
uint32_t uiTraceTimerGetFrequency(void) { return configTICK_RATE_HZ; }
uint32_t uiTraceTimerGetValue(void) { return(xTaskGetTickCount() - ulEntryTime); }