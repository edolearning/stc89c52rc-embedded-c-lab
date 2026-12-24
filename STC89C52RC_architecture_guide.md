# STC89C52RC: "Know Enough to Be Dangerous" Architecture Guide

## 1. Core & Clocking (12T Architecture)
* **CPU Core:** 8-bit Intel MCS-51 (8052) instruction set with STC enhancements.
* **12T Machine Cycle:** By default (`cpu_6t_enabled=False`), **1 Machine Cycle = 12 Oscillator Clock Ticks**.
  * With an **11.0592 MHz** crystal:
    $$\text{Machine Cycle Frequency} = \frac{11,059,200\text{ Hz}}{12} = 921,600\text{ Hz} \quad (\approx 1.085\,\mu\text{s per cycle})$$
  * Why **11.0592 MHz**? Dividing 921,600 Hz by 32 and then by 3 yields **9,600 baud** with **0.00% timing error**—a 12.000 MHz crystal creates ~8.5% baud error at 9600 bps and corrupts UART text.
* **6T Mode (Optional):** STC89 chips support a 6-clock mode (`cpu_6t_enabled=True` in `stcgal`) that doubles execution speed and timer tick rates for the same crystal.

---

## 2. Memory Map (Harvard Architecture)
Code and Data live in separate address spaces:

| Memory Region | Size | Address Range | SDCC Keyword | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **Flash (Code)** | 8 KB | `0x0000 – 0x1FFF` | `__code` | Stores program + `const` lookup tables. |
| **Internal RAM (Lower)** | 128 B | `0x00 – 0x7F` | `__data` | Fast direct access; holds R0–R7 register banks (`0x00–0x1F`) & bit-addressable area (`0x20–0x2F`). |
| **Internal RAM (Upper)** | 128 B | `0x80 – 0xFF` | `__idata` | Indirect access only (`@R0`/`@R1`); used for the **Hardware Stack** (grows *upward* from `SP`). |
| **SFR Space** | 128 B | `0x80 – 0xFF` | `__sfr` / `__sbit` | Shares `0x80–0xFF` addresses with `idata`, but accessed via **direct addressing** (e.g., `P1`, `TMOD`, `SBUF`). |
| **Aux XRAM (On-chip)** | 256 B | `0x0000 – 0x00FF` | `__xdata` | Enabled by default (`xram_enabled=True`); accessed via `MOVX @DPTR`. |
| **Data Flash (EEPROM)** | 6 KB | Sector-addressed | *(ISP SFRs)* | Non-volatile storage written via STC's `ISP_DATA/ADDR/CMD/TRIG` registers. |

> **Stack Trap:** Because the 8051 stack grows *upward* inside 256 bytes of RAM, deep function nesting or large local arrays will quickly overwrite global variables. Keep local variables small and use `static` or `__xdata` for buffers.

---

## 3. GPIO Ports (`P0`, `P1`, `P2`, `P3`)
The STC89C52RC has four 8-bit quasi-bidirectional ports (plus `P4` on 44-pin packages):

* **Quasi-Bidirectional Behavior (Weak Pull-Up):**
  * Writing `1` turns on a weak internal pull-up (~50 kΩ): the pin reads ~5V, and an external button can safely pull it to `GND` without shorting.
  * Writing `0` turns on a strong N-MOSFET pull-down (~20 mA sink capacity).
  * **Rule for Reading Inputs:** Always write `1` to a pin (`P1_2 = 1;`) before reading its logic level (`if (P1_2 == 0)`), otherwise the internal pull-down holds it permanently at `0`.
  * **Active-Low LEDs:** Always wire LEDs between `5V` → `Resistor` → `LED` → `MCU Pin` (`0` = ON, `1` = OFF), because pins sink ~20 mA easily but source < 250 µA.
* **Port 0 (`P0.0 – P0.7`) Quirks:**
  * True **open-drain** (no internal pull-ups). Writing `1` puts `P0` in high-impedance (floating) state unless external pull-up resistors (typically 4.7 kΩ–10 kΩ SIP resistor pack) are installed on your board.
* **Port 3 (`P3.0 – P3.7`) Alternate Functions:**
  * `P3.0`: **RXD** (UART Receive)
  * `P3.1`: **TXD** (UART Transmit)
  * `P3.2`: **INT0** (External Interrupt 0)
  * `P3.3`: **INT1** (External Interrupt 1)
  * `P3.4`: **T0** (Timer 0 External Counter Input)
  * `P3.5`: **T1** (Timer 1 External Counter Input)
  * `P3.6` / `P3.7`: External RAM `WR` / `RD` strobes

---

## 4. Timers (`Timer 0`, `Timer 1`, `Timer 2`)
All three are **16-bit up-counters** that overflow from `0xFFFF` → `0x0000` and set an interrupt flag (`TF0`, `TF1`, `TF2`):

* **Timer 0 & Timer 1** (controlled by `TMOD` and `TCON`):
  * **Mode 1 (16-bit manual reload):** Counts `0x0000` to `0xFFFF`. Must reload `THx` and `TLx` inside the ISR.
  * **Mode 2 (8-bit auto-reload):** `TLx` counts `0x00–0xFF` and automatically reloads from `THx` on overflow—ideal for jitter-free UART baud rate generation.
* **Timer 2** (controlled by `T2CON` and `RCAP2H`/`RCAP2L`):
  * True **16-bit auto-reload** timer AND dedicated **UART baud rate generator** (freeing Timer 1 for general timing tasks).

---

## 5. UART Serial Port
* Single full-duplex hardware UART on **`P3.0` (RXD)** and **`P3.1` (TXD)**.
* **Mode 1 (8-N-1, variable baud rate):** Set `SCON = 0x50` (8-bit UART, `REN = 1` receive enabled).
* **Baud Rate Formula (Timer 1 Mode 2, `SMOD = 0`):**
  $$\text{TH1} = 256 - \frac{F_{\text{osc}}}{12 \times 32 \times \text{Baud}}$$
  * For `11.0592 MHz` and `9600 bps`: $\text{TH1} = 256 - 3 = 253 = \mathbf{0xFD}$.
* **Single Buffer Register (`SBUF`):** Writing `SBUF = 'A';` starts transmission (poll `TI` flag, then clear `TI = 0`); reading `c = SBUF;` retrieves received bytes (triggered when `RI == 1`, then clear `RI = 0`).

---

## 6. Interrupt Vector Table (SDCC Syntax)
In SDCC, interrupt functions use `__interrupt(N)` where `N` maps to the hardware vector address (`0x0003 + 8 * N`):

| Vector `#` | Source | Flag | Vector Address | Notes |
| :---: | :--- | :--- | :---: | :--- |
| **`0`** | External Interrupt 0 (`P3.2`) | `IE0` | `0x0003` | Falling-edge (`IT0=1`) or low-level (`IT0=0`) |
| **`1`** | Timer 0 Overflow | `TF0` | `0x000B` | Flag auto-clears on ISR entry |
| **`2`** | External Interrupt 1 (`P3.3`) | `IE1` | `0x0013` | Falling-edge (`IT1=1`) or low-level (`IT1=0`) |
| **`3`** | Timer 1 Overflow | `TF1` | `0x001B` | Flag auto-clears on ISR entry |
| **`4`** | UART Serial (`RI` or `TI`) | `RI`/`TI` | `0x0023` | **Must clear `RI=0` / `TI=0` manually in ISR** |
| **`5`** | Timer 2 Overflow / EXF2 | `TF2` | `0x002B` | **Must clear `TF2=0` manually in ISR** |

* **Global Enable:** Set `EA = 1;` plus the individual enable bit (`ET0 = 1`, `ES = 1`, `EX0 = 1`, etc.).

---

## 7. STC-Specific Bootloader & Watchdog Notes
* **Cold-Boot ISP:** The factory bootloader lives in protected ROM at the top of memory and runs for ~100–200 ms on **power-on reset** (not the external `RST` pin). If it sees a valid sync stream on `P3.0` (`RXD`), it flashes user code; otherwise it jumps to `0x0000`.
* **Watchdog Timer (`WDT_CONTR` at `0xE1`):** Once enabled in software (or via `watchdog_por_enabled=True` in `stcgal`), your firmware must periodically write the clear bit (`WDT_CONTR |= 0x10;`) or the MCU automatically resets.
