# RTOS Laboratory Work #5 - Variant 7

This project demonstrates the use of **Direct-to-Task Notifications** and **Software Timers** in FreeRTOS.
The scenario implements a **System Watchdog** mechanism to monitor and detect system "freezes".

---

## 👨‍💻 Student Information
* **Variant:** 7
* **Topic:** Simulated System Watchdog (Watchdog Kick & Handler).
* **Mechanisms:** `xTaskNotifyGive`, `ulTaskNotifyTake`, `xTimerCreate` (Periodic & One-shot).

---

## ⚙️ Project Description

The system models a critical embedded system pattern where a watchdog timer ensures the device has not frozen.

### 1. Task Logic

* **`MainTask`**:
    * Simulates the main system workload (dummy calculations).

* **`WatchdogKickTask` (The Kicker)**:
    * Acts as the system "heartbeat".
    * Waits for a signal from the Periodic Timer.
    * **Normal Operation:** Sends a notification ("kick") to the `Handler` task and **resets** the Watchdog Timer to prevent a system crash.
    * **Freeze Simulation:** Has a 20% random chance to simulate a "freeze" — the task delays intentionally and fails to send the "kick" in time, causing the Watchdog to expire.

* **`WatchdogHandlerTask` (The Monitor)**:
    * Uses `ulTaskNotifyTake()` as a **counting semaphore** to count the number of successful activity confirmations (kicks).
    * If a **Timeout** occurs (Watchdog Timer expires), the task receives a special notification from the timer callback and logs a "SYSTEM RESET" alarm message.

### 2. Software Timers

1.  **KickTimer (Periodic):**
    * Period: **500 ms**.
    * Purpose: Wakes up the `WatchdogKickTask` to perform a system health check.

2.  **WDTTimer (One-Shot):**
    * Period (Timeout): **2000 ms**.
    * Purpose: This is the actual Watchdog. It is **reset** (to 0) upon every successful "kick". If the system "freezes" and fails to reset the timer within 2 seconds, the callback function is triggered to signal an alarm.

---

## 🚀 How to Run

1.  Open the `RTOSDemo.sln` solution in Visual Studio.
2.  Copy the Lab 5 code (Variant 7) into `main.c`.
3.  Ensure that timers are enabled in `FreeRTOSConfig.h`:
    ```c
    #define configUSE_TIMERS 1
    ```
4.  Build and Run the project (F5).

---

## ✅ Expected Output

The console demonstrates normal operation (accumulating kick counts) and a simulated crash:

1.  **Normal Case:** The Kicker resets the timer, and the Handler counts the events.
2.  **Freeze Case:** The Kicker simulates a freeze, the One-Shot timer expires, and the Handler reports an ALARM.

```text
--- Lab 5 Variant 7: Simulated Watchdog ---
--- Kick Period: 500ms | Timeout: 2000ms ---

[KickTask] System Alive. Kicking Watchdog.
    [Handler] Kick received. Total Kicks: 1

[KickTask] System Alive. Kicking Watchdog.
    [Handler] Kick received. Total Kicks: 2

...

[KickTask] >>> SIMULATING SYSTEM FREEZE... (No kick sent)
[KickTask] >>> Waiting for Watchdog Timeout...

!!! [Handler] ALARM: WATCHDOG TIMEOUT DETECTED !!!
!!! [Handler] System simulated RESET. Kicks before crash: 5

[KickTask] System Alive. Kicking Watchdog.
    [Handler] Kick received. Total Kicks: 1