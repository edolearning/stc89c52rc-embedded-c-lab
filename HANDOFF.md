# STC89C52RC Development Environment & Project Handoff Document

> **Purpose:** Use this document to recreate the exact Ubuntu development environment, hardware wiring, VS Code workflow, and code projects built for the **STC89C52RC Minimal System Development Board**, or paste it into a new Gemini Pro chat as complete context.

---

## 1. Hardware Summary & Critical Findings
* **MCU:** `STC89C52RC` (40-pin DIP, 8 KB Code Flash, 6 KB EEPROM, 256 B Internal RAM + 256 B XRAM, 12T mode default, BSL v6.6C).
* **Crystal Oscillator:** ~`11.0592 MHz` class (`11.318 MHz` measured via `stcgal`).
* **Onboard USB Port Quirk:** The board's built-in Mini/Micro-USB port provides **5V power only** (the onboard CH340 does not enumerate over USB on Linux or Windows). **Do not use the onboard USB port for flashing.**
* **Working Programmer:** **GAOHOU Raspberry Pi USB-to-TTL Serial Cable (`PL2303HX` chipset)**—works out of the box on Ubuntu as `/dev/ttyUSB0` via the built-in `pl2303` kernel driver.
* **Onboard LEDs:**
  * `D4`: Solid power indicator LED.
  * `RX` & `TX`: Active-low user/status LEDs wired directly to **`P3.0` (RXD)** and **`P3.1` (TXD)** (`0` = ON, `1` = OFF).

### Exact 4-Wire Connection (PL2303HX Cable → STC89C52 Board)
*(Leave the board's onboard USB cable unplugged so the red wire cleanly supplies all 5V power.)*

| PL2303HX Wire Color | Signal | STC89C52 Board Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Black** | `GND` | `GND` | Common ground |
| **Green** | `TXD` (PC Out) | `P3.0` (`RXD`) | Crossed TX → RX |
| **White** | `RXD` (PC In) | `P3.1` (`TXD`) | Crossed RX → TX |
| **Red** | `+5V` | `5V` / `VCC` | Disconnect/reconnect (or toggle board power switch) to cold-boot flash |

---

## 2. Ubuntu Toolchain & Python `venv` Setup
Run these commands on Ubuntu to install `sdcc`, create the `~/stc89-projects` workspace with an isolated Python virtual environment for `stcgal` and `pyserial`, and configure serial port permissions:

```bash
# 1. Install compiler and Python venv packages
sudo apt update
sudo apt install -y python3-venv python3-pip sdcc

# 2. Grant serial port access (log out and back in once after running)
sudo usermod -aG dialout $USER

# 3. Create workspace and Python virtual environment
mkdir -p ~/stc89-projects/.vscode ~/stc89-projects/build
cd ~/stc89-projects
python3 -m venv .venv
source .venv/bin/activate
pip install --upgrade pip
pip install stcgal pyserial
```

### Verify Board Handshake
```bash
source ~/stc89-projects/.venv/bin/activate
stcgal -p /dev/ttyUSB0
```
* When `stcgal` prints `Waiting for MCU, please cycle power:`, toggle the board's **power switch OFF/ON** (or unplug and replug the **Red +5V** wire). Note: pressing the Reset button does *not* trigger the STC bootloader; only a 5V power cycle does.

---

## 3. VS Code Configuration (One-Key Build & Flash)
Install the **Microsoft C/C++** extension (`ms-vscode.cpptools`) in VS Code, then create these two files inside `~/stc89-projects/.vscode/`:

### `~/stc89-projects/.vscode/c_cpp_properties.json`
```json
{
    "configurations": [
        {
            "name": "SDCC-8051",
            "includePath": [
                "${workspaceFolder}/**",
                "/usr/share/sdcc/include",
                "/usr/share/sdcc/include/mcs51"
            ],
            "defines": [
                "__SDCC",
                "__SDCC_mcs51",
                "__sfr=volatile unsigned char",
                "__sbit=volatile unsigned char",
                "__bit=unsigned char",
                "__data=",
                "__idata=",
                "__xdata=",
                "__code=",
                "__at(x)="
            ],
            "compilerPath": "/usr/bin/gcc",
            "cStandard": "c99",
            "intelliSenseMode": "linux-gcc-x64"
        }
    ],
    "version": 4
}
```

### `~/stc89-projects/.vscode/tasks.json`
*(Press **`Ctrl + Shift + B`** on any open `.c` file to compile with SDCC into `build/` and immediately invoke `stcgal`.)*
```json
{
    "version": "2.0.0",
    "tasks": [
        {
            "label": "Build & Flash STC89",
            "type": "shell",
            "command": "mkdir -p build && sdcc -mmcs51 -o build/ ${file} && ${workspaceFolder}/.venv/bin/stcgal -p /dev/ttyUSB0 build/${fileBasenameNoExtension}.ihx",
            "group": {
                "kind": "build",
                "isDefault": true
            },
            "presentation": {
                "reveal": "always",
                "panel": "dedicated",
                "clear": true
            },
            "problemMatcher": []
        },
        {
            "label": "Build Only (SDCC)",
            "type": "shell",
            "command": "mkdir -p build && sdcc -mmcs51 -o build/ ${file}",
            "group": "build",
            "presentation": {
                "reveal": "always",
                "panel": "dedicated"
            },
            "problemMatcher": []
        }
    ]
}
```

---

## 4. Shared Project Header (`~/stc89-projects/port.h`)
Maps Michael J. Pont's *Embedded C* conventions and SDCC 8051 SFRs cleanly for this board:

```c
#ifndef _PORT_H
#define _PORT_H

#include <8052.h>
#include <stdint.h>

// Clock configuration (12T mode default on STC89C52RC)
#define OSC_FREQ_HZ     (11059200UL)
#define OSC_PER_INST    (12)

// Type aliases compatible with Michael J. Pont's Embedded C
typedef uint8_t  tByte;
typedef uint16_t tWord;
typedef uint32_t tLong;

// Onboard & External Pin Mappings (Active-Low LEDs)
#define LED_RX          P3_0
#define LED_TX          P3_1
#define LED_EXT1        P1_0
#define LED_EXT2        P1_1
#define BTN_INPUT       P1_2

#define LED_ON          (0)
#define LED_OFF         (1)

#endif
```

---

## 5. Working Starter Programs

### A. Verified LED Blink (`~/stc89-projects/blink.c`)

Blinks the onboard `RX` (`P3.0`) and `TX` (`P3.1`) LEDs as well as `P1` and `P2`:

```c
#include "port.h"

void delay_ms(tWord ms) {
    tWord i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 115; j++);
}

void main(void) {
    while (1) {
        P1 = 0x00;
        P2 = 0x00;
        LED_RX = LED_ON;
        LED_TX = LED_ON;
        delay_ms(500);

        P1 = 0xFF;
        P2 = 0xFF;
        LED_RX = LED_OFF;
        LED_TX = LED_OFF;
        delay_ms(500);
    }
}
```

### B. UART Serial "Hello World" & Echo (`~/stc89-projects/uart_hello.c`)

```c
#include "port.h"

void uart_init(void) {
    SCON = 0x50;        // Mode 1: 8-bit UART, variable baud rate, REN=1
    TMOD &= 0x0F;       // Preserve Timer 0 bits
    TMOD |= 0x20;       // Timer 1 Mode 2: 8-bit auto-reload
    TH1 = 0xFD;         // 9600 baud @ 11.0592 MHz (SMOD=0)
    TL1 = 0xFD;
    TR1 = 1;            // Start Timer 1
}

void uart_putc(char c) {
    SBUF = c;
    while (!TI);
    TI = 0;
}

void uart_puts(const char *str) {
    while (*str) {
        uart_putc(*str++);
    }
}

char uart_getc(void) {
    while (!RI);
    RI = 0;
    return SBUF;
}

void main(void) {
    char rx;

    uart_init();
    uart_puts("\r\n====================================\r\n");
    uart_puts("Hello from STC89C52RC @ 9600 baud!\r\n");
    uart_puts("Type anything to echo back:\r\n");

    while (1) {
        rx = uart_getc();
        if (rx == '\r') {
            uart_puts("\r\n");
        } else {
            uart_putc(rx);
        }
    }
}
```

Open the serial monitor on Ubuntu:

```bash
~/stc89-projects/.venv/bin/python -m serial.tools.miniterm /dev/ttyUSB0 9600
```

Press **`Ctrl + ]`** to exit `miniterm`.

### C. Cooperative Time-Triggered Scheduler (`~/stc89-projects/proj3_scheduler.c`)

Implements Michael J. Pont's `SCH51` cooperative scheduler using **Timer 2 (`__interrupt(5)`)** in 16-bit auto-reload mode (`RCAP2 = 0xFC66` for a `1.000 ms` tick @ `11.0592 MHz`):

```c
#include "port.h"

#define SCH_MAX_TASKS (4)

typedef struct {
    void (*pTask)(void);
    tWord Delay;
    tWord Period;
    tByte RunMe;
} sTask;

static sTask SCH_tasks_G[SCH_MAX_TASKS];

void SCH_Init_T2(void) {
    tByte i;

    for (i = 0; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask = 0;
    }

    T2CON = 0x00;
    RCAP2H = 0xFC;
    RCAP2L = 0x66;
    TH2 = 0xFC;
    TL2 = 0x66;
    ET2 = 1;
    TR2 = 1;
}

tByte SCH_Add_Task(void (*pFunction)(void), tWord Delay, tWord Period) {
    tByte index = 0;

    while ((SCH_tasks_G[index].pTask != 0) && (index < SCH_MAX_TASKS)) {
        index++;
    }
    if (index == SCH_MAX_TASKS) {
        return SCH_MAX_TASKS;
    }

    SCH_tasks_G[index].pTask = pFunction;
    SCH_tasks_G[index].Delay = Delay;
    SCH_tasks_G[index].Period = Period;
    SCH_tasks_G[index].RunMe = 0;
    return index;
}

void SCH_Update(void) __interrupt(5) {
    tByte index;

    TF2 = 0; // Must clear Timer 2 flag manually in software

    for (index = 0; index < SCH_MAX_TASKS; index++) {
        if (SCH_tasks_G[index].pTask) {
            if (SCH_tasks_G[index].Delay == 0) {
                SCH_tasks_G[index].RunMe += 1;
                if (SCH_tasks_G[index].Period) {
                    SCH_tasks_G[index].Delay = SCH_tasks_G[index].Period;
                }
            } else {
                SCH_tasks_G[index].Delay -= 1;
            }
        }
    }
}

void SCH_Dispatch_Tasks(void) {
    tByte index;

    for (index = 0; index < SCH_MAX_TASKS; index++) {
        if (SCH_tasks_G[index].RunMe > 0) {
            (*SCH_tasks_G[index].pTask)();
            SCH_tasks_G[index].RunMe -= 1;
            if (SCH_tasks_G[index].Period == 0) {
                SCH_tasks_G[index].pTask = 0;
            }
        }
    }
}

void Task_Blink_Fast(void) {
    LED_RX = !LED_RX;
}

void Task_Blink_Slow(void) {
    LED_TX = !LED_TX;
}

void main(void) {
    SCH_Init_T2();
    SCH_Add_Task(Task_Blink_Fast, 0, 200);
    SCH_Add_Task(Task_Blink_Slow, 50, 1000);
    EA = 1;

    while (1) {
        SCH_Dispatch_Tasks();
        PCON |= 0x01; // Enter Idle until the next 1 ms interrupt
    }
}
```

## 6. Key Architecture & SDCC Cheat Sheet

1. Keil C51 → SDCC equivalents: `#include <8052.h>`, `__interrupt(N)`, `__sbit`, `__sfr`, `__code`, `__data`, `__idata`, `__xdata`.
2. GPIO inputs: Always write `1` to a port pin (`P1_2 = 1;`) before reading it so the weak internal pull-up (~50 kΩ) is active.
3. Port 0 (`P0.0–P0.7`): Open-drain; requires external 4.7 kΩ–10 kΩ pull-up resistors when driving high.
4. STC89 watchdog SFR: `__sfr __at(0xE1) WDT_CONTR;` — write `0x35` to enable (~2.09 s timeout @ 11.0592 MHz), then write `WDT_CONTR |= 0x10;` periodically to clear it.
5. Next planned steps:
   - Test `uart_hello.c` over `miniterm` at 9600 baud.
   - Build Project 4 from Pont's Embedded C (non-blocking ring-buffer UART telemetry + LED control on `P1.0`).
   - Interface external hardware (pushbuttons, 16x2 HD44780 LCD, 7-segment display, or DS18B20 temperature sensor).

