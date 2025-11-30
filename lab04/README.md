# RTOS Laboratory Work #4 - Variant 7

This project demonstrates task synchronization using a **Binary Semaphore** to implement a "Deferred Interrupt Processing" pattern.

## Student Information
* **Variant:** 7
* **Mechanism:** Binary Semaphore (ISR to Task Synchronization)
* **Tasks:** 2 (ISR Emulator, Logger)
* **Platform:** FreeRTOS Windows Simulator (MSVC)

## [cite_start]Task Description [cite: 19]

The goal is to simulate an Interrupt Service Routine (ISR) that captures a hardware event and signals a background task to process it. This keeps the ISR short and delegates heavy processing to a task.

1.  **Binary Semaphore (`xBinarySemaphore`):**
    * Created using `xSemaphoreCreateBinary()`.
    * Initially empty (taken).
    * Used to signal the occurrence of an event from the "ISR" to the handler task.

2.  **Task: ISR Emulator (`vISREmulator`):**
    * **Role:** Simulates a hardware timer or external interrupt.
    * **Period:** Fires every **400 ms**.
    * **Action:** Prints "Hardware Event Triggered" and releases the semaphore (`xSemaphoreGive`) to wake up the logger.

3.  **Task: Logger (`vLogger`):**
    * **Role:** A handler task responsible for processing the event.
    * **Behavior:** Waits in the Blocked state calling `xSemaphoreTake(..., portMAX_DELAY)`.
    * **Action:** Unblocks immediately when the semaphore is given, processes the event (prints to console), and waits for the next one.

## How to Run
1.  Open `RTOSDemo.sln` in Visual Studio.
2.  Ensure `main.c` contains the **Lab 4 (Variant 7)** code.
3.  Exclude conflicting main files (like `main_blinky.c` or previous labs) from the build.
4.  Build and Run (F5).

## Expected Output
The console will show the "ISR" firing every 400 ticks, followed immediately by the "Logger" processing the message.

```text
Starting Lab 4 (Variant 7: Fixed Loop)...

[ISR Emulator] Hardware Event Triggered! (Tick: 400)
   >>> [Logger] Event Processed successfully at Tick: 401

[ISR Emulator] Hardware Event Triggered! (Tick: 800)
   >>> [Logger] Event Processed successfully at Tick: 801

[ISR Emulator] Hardware Event Triggered! (Tick: 1200)
   >>> [Logger] Event Processed successfully at Tick: 1201