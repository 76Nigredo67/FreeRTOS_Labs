# RTOS Laboratory Work #3 - Variant 7

This project demonstrates inter-task communication in FreeRTOS using Queues, focusing on data processing and statistical analysis between tasks.

## Student Information
* **Variant:** 7
* **Number of Tasks:** 3 (Producer, Consumer, Monitor)
* **Platform:** FreeRTOS Windows Simulator (MSVC)

## Task Description
1.  **Queue Configuration:**
    * **Type:** Structure `data_packet_t` containing:
        * `uint8_t ch` (Character)
        * `uint16_t data` (Numeric value)
    * **Length:** 10 items.

2.  **Producer Task:**
    * Generates a sequence of characters ('A'-'Z') and incrementing numeric data.
    * [cite_start]Sends data to the queue with a **150ms timeout**[cite: 45].
    * If the queue is full and the timeout expires, a warning is printed.

3.  **Consumer Task:**
    * [cite_start]Waits for data from the queue with a **500ms timeout**[cite: 45].
    * Upon receiving data, it updates global statistics (total sum and sample count) for the Monitor task.
    * Prints the received character and data value.

4.  **Monitor Task (Additional Task):**
    * Periodically (every 1000ms) accesses the shared statistics gathered by the Consumer.
    * [cite_start]Calculates and displays the **average value** of the `data` field received so far[cite: 45].

## How to Run
1.  Open `RTOSDemo.sln` in Visual Studio.
2.  Ensure `main.c` contains the **Variant 7** code.
3.  Exclude other main files (like `main_blinky.c` or previous lab files) from the build.
4.  Build and Run (F5).

## Expected Output
The console will display:
- **[Producer]**: Sending characters and numbers (e.g., `Sent ch: 'A', data: 110`).
- **[Consumer]**: Confirming receipt and showing the running total count (e.g., `Total processed: 5`).
- **[Monitor]**: Periodically calculating and printing the average (e.g., `====== [Monitor] Average Value: 130.00 ======`).