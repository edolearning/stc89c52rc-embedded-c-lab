# Permanent Fix for STC89 Parasitic Back-Powering (Series Diode Mod)

## 1. Why This Happens
When you unplug the **Red (`+5V`)** wire to cold-boot the STC89C52RC for flashing, the USB-to-TTL adapter's **Green (`TXD`)** wire stays at **`+3.3V` (UART idle state)**. That `3.3V` leaks through the microcontroller's internal ESD protection diode on pin `P3.0` (`RXD`) onto the board's `VCC` rail:
* **Symptom:** The onboard `TX` LED glows dimly even with `+5V` unplugged, and `stcgal` fails with `Protocol error: incorrect frame start` because the MCU never drops to `0V` for a true cold reset.

---

## 2. How the Series Diode Fixes It
Placing a small signal diode (such as a **1N4148**, **1N4001–1N4007**, or **1N5819** Schottky) in series on the **Green (`TXD`)** line blocks current from flowing *from* the USB-TTL adapter *into* `P3.0` when `5V` is disconnected, while still allowing the adapter to pull `P3.0` to `0V` (LOW) to send data bits.

* **When `TXD` is HIGH (`3.3V`) and board `5V` is OFF:** Diode is reverse-biased → **0 mA leak** → board drops cleanly to `0.0V` (`TX` LED turns completely off).
* **When `TXD` is HIGH (`3.3V`) and board `5V` is ON:** Diode is reverse-biased → STC89's internal weak pull-up (~50 kΩ) on `P3.0` holds `RXD` cleanly at **`5.0V` (logic HIGH)**.
* **When `TXD` pulses LOW (`0V`):** Diode is forward-biased → adapter pulls `P3.0` down to **`~0.6V` (logic LOW)** (or `~0.2V` with a Schottky diode), cleanly registering every UART bit.

---

## 3. Exact Wiring Diagram (Orientation Matters!)

```text
  PL2303HX Cable                          STC89C52RC Board
 ┌──────────────┐                        ┌────────────────┐
 │              │                        │                │
 │  Black (GND) ├────────────────────────┤ GND            │
 │              │                        │                │
 │  White (RXD) ├────────────────────────┤ P3.1 (TXD)     │
 │              │                        │                │
 │  Green (TXD) ├───────►|───────────────┤ P3.0 (RXD)     │
 │              │     Diode              │                │
 │              │  (Stripe toward        │                │
 │              │   Green wire!)         │                │
 │              │                        │                │
 │  Red (+5V)   ├──────[ Switch ]────────┤ 5V / VCC       │
 └──────────────┘                        └────────────────┘
```

### Critical Orientation Rule
* **Cathode (band / stripe end of the diode)** → Connects to the **Green (`TXD`) wire** of the PL2303HX cable.
* **Anode (non-stripe end of the diode)** → Connects to **`P3.0` (`RXD`)** on the STC89C52 board.

*(If you put the diode backward, the PC will not be able to pull `P3.0` low and `stcgal` will not detect the MCU—just flip it around if that happens.)*

---

## 4. Recommended Parts & Breadboard/Inline Build
* **Best Diode Choice:** **1N4148** (fast switching small-signal diode) or **1N5819** (Schottky diode, lowest voltage drop `~0.2V`). Standard **1N4001–1N4007** rectifier diodes also work reliably up to `115200` baud.
* **Optional Power Toggle Switch:** Put a small slide/toggle switch or breadboard jumper on the **Red (`+5V`)** line so you can power-cycle the board with a single click instead of unplugging jumper pins.
