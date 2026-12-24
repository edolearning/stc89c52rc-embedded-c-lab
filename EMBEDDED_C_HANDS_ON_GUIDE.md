# Hands-On Embedded C Laboratory

## Companion Course for Michael J. Pont's *Embedded C*

**Target platform:** STC89C52RC, 11.0592 MHz, SDCC, Ubuntu, VS Code, and a PL2303HX USB-to-TTL cable

This guide is an original practical curriculum based on common *Embedded C* themes. It is not a transcription or replacement for the book. Read the corresponding concepts in your edition of the book, then complete these projects on the board. Chapter numbers below are a suggested study sequence, not a claim about the publisher's exact table of contents.

---

## 1. How to Use This Guide

### Recommended learning cycle

For every chapter:

1. Read the matching book section.
2. Explain the target hardware behavior in plain language.
3. Build the smallest working example.
4. Measure or observe the result.
5. Add an error case.
6. Repeat with the existing code removed.
7. Record a short result, limitation, and lesson.

### Course workspace

```bash
mkdir -p ~/stc89-projects/{src,include,build,logs}
cd ~/stc89-projects
```

Keep one source file per project:

```text
~/stc89-projects/
  port.h
  blink.c
  button.c
  seven_segment.c
  timer.c
  uart_hello.c
  uart_buffer.c
  scheduler.c
  watchdog.c
  lcd.c
  final_station.c
```

Build one project at a time:

```bash
mkdir -p build
sdcc -mmcs51 -o build/blink.ihx blink.c
.venv/bin/stcgal -p /dev/ttyUSB0 build/blink.ihx
```

After a successful build, cycle power. Pressing only the board reset button does not start the bootloader.

### Common header

Create `port.h`:

```c
#ifndef PORT_H
#define PORT_H

#include <8052.h>
#include <stdint.h>

#define OSC_FREQ_HZ (11059200UL)
#define OSC_PER_INST (12)

typedef uint8_t tByte;
typedef uint16_t tWord;
typedef uint32_t tLong;

#define LED_ON  (0)
#define LED_OFF (1)
#define LED_RX P3_0
#define LED_TX P3_1
#define LED_EXT1 P1_0
#define LED_EXT2 P1_1
#define BTN_INPUT P1_2

#endif
```

### Acceptance record

For every project, record:

| Item | Value |
| --- | --- |
| Source file | |
| Build command | |
| Flash result | |
| Measured behavior | |
| Failure observed | |
| Root cause | |
| Remaining limitations | |

---

# Chapter 1: The Embedded C Development Environment

## Concepts

- A microcontroller is not a conventional desktop computer.
- Firmware controls hardware directly.
- Flash memory contains instructions.
- Internal RAM and XRAM hold mutable data.
- I/O registers represent electrical hardware.
- `main()` normally never returns.

## Project 1A: Board identification

Identify these values from `stcgal` and the board:

- Crystal frequency
- CPU mode
- Code size
- Internal RAM
- XRAM
- Device signature
- Serial port

```bash
ls -l /dev/ttyUSB*
.venv/bin/stcgal -p /dev/ttyUSB0
```

## Project 1B: Controlled flash cycle

Build and flash `blink.c`. Use one power cycle per flash attempt.

Observe:

- Cold boot behavior
- Normal reset behavior
- TX and RX LED polarity
- The difference between compiling and flashing

## Checklist

- [ ] Serial cable is wired TX-to-RX and RX-to-TX.
- [ ] Ground is shared.
- [ ] The onboard USB cable is disconnected.
- [ ] `dialout` group access is working after a logout/login.
- [ ] The build produces a `.ihx` file.

## Exercises

1. Compile with and without `-mmcs51`.
2. Deliberately remove `main()` and explain the linker failure.
3. Change an LED delay and predict the resulting duty cycle.

---

# Chapter 2: C Fundamentals for Small Targets

## Concepts

- Integer width and signedness
- Fixed-width types
- `unsigned char`, `unsigned int`, and overflow
- `const`, `volatile`, and `static`
- Bit masks
- Structures
- Function-call cost
- The 8051 hardware stack

Useful `stdint.h` types:

```c
uint8_t  byte_value;
uint16_t word_value;
uint32_t long_value;
int8_t   signed_byte;
```

`volatile` is important for variables shared with interrupt service routines or hardware registers.

```c
volatile uint16_t milliseconds;
volatile uint8_t  receive_flag;
```

Do not assume `int` is 32 bits. SDCC on 8051 uses 16-bit `int` unless a different target model is selected.

## Project 2A: Integer and memory experiment

Create a program that prints results through UART:

```c
uint8_t counter = 255;

counter += 1; // Result: 0
```

Then test:

```c
uint16_t milliseconds = 65535;
milliseconds += 1; // Result: 0
```

Print `sizeof(uint8_t)`, `sizeof(uint16_t)`, and `sizeof(uint32_t)` to verify results.

## Project 2B: LED pattern engine

Replace a hard-coded blink with a bit pattern:

```c
uint8_t pattern[] = {0x01, 0x03, 0x07, 0x0F};

for (uint8_t i = 0; i < sizeof(pattern); i++) {
    P1 = pattern[i];
    delay_ms(250);
}
```

## Exercises

1. Replace each `delay_ms()` call with a named macro.
2. Demonstrate signed 8-bit rollover.
3. Store a 64-byte string in `__code`.
4. Store a 64-byte receive buffer in `__xdata`.

---

# Chapter 3: GPIO and the Electrical Interface

## Concepts

- Quasi-bidirectional I/O
- Push-pull and open-drain behavior
- Active-high and active-low outputs
- External pull-ups and pull-downs
- Input conditioning
- Load and sink/source limits

`P1` and `P2` are not interchangeable with `P3.0` and `P3.1` at all times because P3 pins may provide UART or interrupt functions.

## Project 3A: External LED

Use P1.0, P1.1, or P1.2.

```text
5V --- 220 ohm --- LED anode
LED cathode --- MCU pin
```

Write `0` to turn the LED on.

## Project 3B: Pushbutton

Use P1.2 with the button to ground:

```text
P1.2 --- button --- GND
P1.2 --- 10 kOhm --- 5V
```

Configure the pin:

```c
P1_2 = 1; // activate the weak pull-up

if (P1_2 == 0) {
    LED_EXT1 = LED_ON;
} else {
    LED_EXT1 = LED_OFF;
}
```

For Port 0, add an external pull-up resistor to the 5 V rail.

## Exercises

1. Operate an LED from P1.0.
2. Operate a second LED from P1.1.
3. Read P1.2.
4. Keep P1.2 held low for three seconds and verify that it is detected.

---

# Chapter 4: The First Real-Time Project - LED, Timing, and State

## Project 4A: Blink without busy-wait

This is intentionally not a high-quality real-time design, but it demonstrates that busy-wait delay is a start.

```c
#include "port.h"

void delay_ms(tWord ms) {
    tWord i, j;
    for (i = 0; i < ms; i++) {
        for (j = 0; j < 115; j++) {
            ;
        }
    }
}

void main(void) {
    while (1) {
        LED_RX = LED_ON;
        LED_TX = LED_OFF;
        delay_ms(500);

        LED_RX = LED_OFF;
        LED_TX = LED_ON;
        delay_ms(500);
    }
}
```

## Project 4B: Moore state machine

Each state controls outputs and has a single transition rule:

```text
ST_IDLE -> ST_RUNNING on button press
ST_RUNNING -> ST_DONE after five seconds
ST_DONE -> ST_IDLE on button press
```

This teaches that embedded software is often a state machine.

## Acceptance test

- LED alternation is stable.
- Button can change state.
- Holding the button does not create multiple transitions.
- The next chapter explains why delay-based timing is limited.

---

# Chapter 5: Switch Debouncing and Human Input

## Why debounce

A mechanical switch can bounce for several milliseconds. A test based on one read may count 10 or 100 transitions.

## Debounce algorithm

```c
typedef enum {
    BUTTON_RELEASED,
    BUTTON_PRESSED
} ButtonState;

static ButtonState state = BUTTON_RELEASED;
static tByte stable_count = 0;

uint8_t button_pressed_edge(void) {
    uint8_t raw = (P1_2 == 0);

    if (raw) {
        if (stable_count < 20) {
            stable_count++;
        }
        if (stable_count == 20 && state == BUTTON_RELEASED) {
            state = BUTTON_PRESSED;
            return 1;
        }
    } else {
        stable_count = 0;
        state = BUTTON_RELEASED;
    }
    return 0;
}
```

Call this function every 5 ms from a timer tick or scheduler.

## Project

- Implement a button press counter.
- Transmit `COUNT=n` through UART.
- Detect a press only once.
- Detect a long press after 1 second.
- Detect a 300 ms double-click sequence.

## Exercises

1. Change the debounce threshold from 20 to 1 and observe extra edges.
2. Hold the button and verify no repeated edges.
3. Release and re-press it and verify exactly two events.

---

# Chapter 6: Timers, Counter Values, and Precise Delay

## Timer 0

Timer 0 is useful for general 16-bit or 8-bit timing. Timer 1 is also available for general work once UART no longer uses it.

## Timer 1 for UART

The UART example uses Timer 1, Mode 2:

```c
TMOD &= 0x0F;
TMOD |= 0x20;
TH1 = 0xFD;
TL1 = 0xFD;
TR1 = 1;
```

At 11.0592 MHz and 12T mode, 9600 baud has low timing error.

## Project 6A: One-second timer

Calculate and implement a timer interrupt that increments `milliseconds` 1000 times per second.

For coarse 1 ms Timer 2 scheduling:

```text
Reload = 0xFC66
```

## Project 6B: Timer-based LED

Replace the busy loop with:

- Timer tick every 1 ms
- Software millisecond counter
- 500 ms LED toggle

## Exercises

1. Change the tick to 2 ms and explain the effect.
2. Measure timer drift over 60 seconds.
3. Switch the crystal to a different frequency in a model and recalculate reload values.

---

# Chapter 7: Interrupts and Critical Sections

## Concepts

- ISR means Interrupt Service Routine.
- ISRs should be short.
- Shared data must be protected.
- Interrupt flags must be cleared.
- A variable modified in an ISR should be `volatile`.
- Interrupt latency is hardware and software dependent.

## Interrupt vector table

| Vector | Source |
| --- | --- |
| 0 | External interrupt 0 |
| 1 | Timer 0 |
| 2 | External interrupt 1 |
| 3 | Timer 1 |
| 4 | UART |
| 5 | Timer 2 |

## Project 7A: External button interrupt

Configure P3.2:

```c
IT0 = 1; // falling edge
EX0 = 1;
EA = 1;
```

ISR:

```c
volatile uint8_t button_event;

void button_isr(void) __interrupt(0) {
    button_event = 1;
}
```

The main loop consumes `button_event`.

## Project 7B: UART interrupt

Implement receive and transmit flags. Do not call a blocking UART function from the ISR.

```c
void uart_isr(void) __interrupt(4) {
    if (RI) {
        RI = 0;
        receive_byte = SBUF;
        receive_ready = 1;
    }
    if (TI) {
        TI = 0;
        transmit_done = 1;
    }
}
```

## Critical section

In SDCC, temporarily protect a section with interrupt state when adding 16-bit or 32-bit shared values:

```c
EA = 0;
shared_counter++;
EA = 1;
```

For a library-quality implementation, save and restore `EA` rather than assuming interrupts were enabled.

## Exercises

1. Add a 1 ms timer ISR.
2. Use it to trigger LED toggles.
3. Add UART receive.
4. Verify that the LED continues to run under serial traffic.

---

# Chapter 8: Watchdog Timers and Failure Recovery

## Concepts

- Hardware watchdog: detects software that stopped servicing the system.
- Reset recovery: return to a known state.
- Watchdog feeding: periodic proof that the control loop is progressing.
- Watchdog window: too-early or too-late refresh may be unsafe.

The STC89 watchdog SFR is `WDT_CONTR` at `0xE1`.

## Project 8A: Watchdog recovery

1. Enable the watchdog.
2. Refresh it in the main loop.
3. Verify normal operation continues.
4. Simulate a stall with an intentional infinite loop.
5. Observe the cold-style recovery and LED pattern.
6. Remove the stall.

```c
__sfr __at(0xE1) WDT_CONTR;

void watchdog_init(void) {
    WDT_CONTR = 0x35;
}

void watchdog_clear(void) {
    WDT_CONTR |= 0x10;
}
```

## Exercises

1. Refresh every 100 ms and verify stability.
2. Stop refreshing for 3 seconds and observe reset behavior.
3. Add a startup code that indicates reset state.

---

# Chapter 9: UART Protocol and Host Communication

## Concepts

- Frame: start bit, data bits, parity, stop bits
- 8-N-1
- TX and RX are separate directions
- Blocking I/O is simple but poor for hard real-time systems
- Protocol parsing belongs in firmware

## Project 9A: Echo command

Commands:

```text
LED ON
LED OFF
STATUS
HELP
```

Expected response:

```text
OK LED ON
OK LED OFF
STATUS uptime=1234 led=0
HELP LED ON|LED OFF|STATUS
```

## Project 9B: Binary framing

Use a robust frame:

```text
0xAA 0x55  LENGTH  TYPE  PAYLOAD  XOR_CHECKSUM
```

Rules:

- Reject invalid start bytes.
- Bound the maximum payload.
- Reject unknown types.
- Use one receive state machine.
- Recover after an invalid frame.

## Test host side

```bash
.venv/bin/python -m serial.tools.miniterm /dev/ttyUSB0 9600
```

Send commands and verify:

- Invalid command
- Long input
- Rapid character input
- CR, LF, and CRLF endings
- Buffer overflow attempts

---

# Chapter 10: Ring Buffers and Non-Blocking I/O

## Concepts

- Producer: interrupt or timer
- Consumer: main loop
- Head and tail indices
- Full and empty rules
- Dropping policy
- Data races

## Ring buffer implementation

```c
#define RX_BUFFER_SIZE 64

static volatile uint8_t rx_buffer[RX_BUFFER_SIZE];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;

uint8_t rx_put(uint8_t byte) {
    uint8_t next = (uint8_t)((rx_head + 1) & (RX_BUFFER_SIZE - 1));

    if (next == rx_tail) {
        return 0;
    }

    rx_buffer[rx_head] = byte;
    rx_head = next;
    return 1;
}

uint8_t rx_get(uint8_t *byte) {
    if (rx_head == rx_tail) {
        return 0;
    }

    *byte = rx_buffer[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1) & (RX_BUFFER_SIZE - 1));
    return 1;
}
```

The buffer size must be a power of two for this mask-based implementation.

## Project

- Put received bytes into the ring buffer in the UART ISR.
- Consume bytes in `main()`.
- Echo only through the transmit state machine.
- Display an overrun marker such as `RING_FULL`.

## Exercises

1. Send 1000 bytes continuously.
2. Verify that no bytes are lost during normal operation.
3. Deliberately fill the buffer and count dropped bytes.
4. Never use heap allocation for the ring buffer.

---

# Chapter 11: Cooperative Scheduling

## Concepts

- Cooperative means tasks return quickly.
- A tick marks elapsed time.
- Each task has delay and period values.
- Dispatch runs ready tasks.
- Idle mode can reduce power consumption.

## Scheduler task structure

```c
typedef struct {
    void (*task)(void);
    tWord delay;
    tWord period;
    tByte run_me;
} SchedulerTask;
```

## Project 11A: Multi-task scheduler

Tasks:

- Fast LED: every 200 ms
- Slow LED: every 1000 ms
- UART consumer: every 10 ms
- Heartbeat status: every 5000 ms

## Timer 2 tick

```c
T2CON = 0x00;
RCAP2H = 0xFC;
RCAP2L = 0x66;
TH2 = 0xFC;
TL2 = 0x66;
ET2 = 1;
TR2 = 1;
EA = 1;
```

## Project 11B: Overload test

Add artificial work to a task and observe which tasks lose timing.

Rules:

- Tasks must not busy-wait.
- Tasks must not block on UART.
- Tasks must not allocate memory.
- Tasks should have bounded execution time.

## Exercises

1. Add a task that blinks P1.0.
2. Remove the idle LED task and verify it stops.
3. Make a task fail to return and explain system degradation.
4. Measure the worst loop dispatch time.

---

# Chapter 12: Seven-Segment and LED Multiplexing

## Hardware model

A 7-segment display generally needs:

- Segment outputs
- A digit-enable transistor or decoder
- A current-limiting resistor

Use current limiting. Do not drive all segments directly without checking board ratings.

## Project

Create a 2- or 4-digit counter from P1 and P2:

1. Define a segment lookup table.
2. Store the digit value.
3. Multiplex each digit every 2 ms.
4. Refresh the display from the scheduler.

Example lookup table:

```c
__code uint8_t seven_segment[] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
```

## Exercises

1. Display 00 through 99.
2. Blank leading zeroes.
3. Add a button-controlled decrement.
4. Add persistence of vision testing.

---

# Chapter 13: HD44780 Character LCD

## Concepts

- Parallel 4-bit interface
- Busy state
- Initialization timing
- Character and cursor addressing
- LCD watchdog and startup delay

Suggested wiring:

```text
LCD RS -> P2.0
LCD RW -> P2.1
LCD E  -> P2.2
LCD D4 -> P2.3
LCD D5 -> P2.4
LCD D6 -> P2.5
LCD D7 -> P2.6
```

Keep contrast and 5 V supply wiring isolated from MCU logic where required.

## Project

Display:

```text
STC89C52RC
T=1234ms C=0042
```

Tasks:

1. Write initialization bytes.
2. Implement a 4-bit write function.
3. Implement command and character functions.
4. Implement `lcd_string()`.
5. Update only changed lines.

## Exercises

1. Draw a custom character.
2. Display uptime.
3. Display button state.
4. Implement an UART status screen.

---

# Chapter 14: External Sensors and Analog Conversion

## STC89 limitation

The STC89C52RC is not an on-board ADC project without external hardware. Do not assume `ADC0` registers exist unless the exact board and device datasheet confirm them.

## Option A: 1-Wire-style temperature sensor

For a DS18B20:

- Use one GPIO pin.
- Use a 4.7 kΩ pull-up.
- Keep timing accurate.
- Protect the MCU pin.
- Treat 1-Wire timing and reset sequences correctly.

Optional status line:

```text
TEMP=24.5C
```

## Option B: Potentiometer

Use an external ADC module such as MCP3008 over SPI, or an analog-to-digital IC over I2C.

Recommended data flow:

```text
ADC -> poll or interrupt -> scale -> state -> UART/LCD
```

## Exercises

1. Log one sensor reading every second.
2. Apply a 3-reading median filter.
3. Apply a bounded moving average.
4. Detect sensor timeout.
5. Reject out-of-range readings.

---

# Chapter 15: EEPROM, Calibration, and Non-Volatile Data

## Concepts

- Flash and EEPROM wear
- Sector or page erasure
- Data validation
- Magic values and format version
- Default data
- Atomic update behavior

The STC89C52RC has EEPROM-like data flash, but access details are STC-specific. Work from the exact device datasheet and stcgal configuration rather than copy assumptions from a newer STC MCU.

## Project

Store:

```c
typedef struct {
    uint16_t magic;
    uint8_t  format_version;
    uint16_t led_period;
    uint32_t run_count;
} SavedSettings;
```

On startup:

1. Read settings.
2. Validate the magic value.
3. Validate the format version.
4. Validate ranges.
5. If invalid, restore defaults.

Before writing:

- Preserve settings in RAM.
- Update only changed fields.
- Avoid continuous writes.
- Add a wear estimate.

---

# Chapter 16: Data Logging and Host Tools

## UART log format

```text
seq=1 uptime=1000 button=0 led=1
seq=2 uptime=2000 button=1 led=1
```

## Project

Create a Python host script that:

- Opens `/dev/ttyUSB0`
- Configures 9600 baud
- Reads lines
- Validates framing
- Prints JSON
- Records CSV

```python
import serial

with serial.Serial("/dev/ttyUSB0", 9600, timeout=1) as port:
    for line in port:
        print(line.decode("ascii", errors="replace").rstrip())
```

## Exercises

1. Detect dropped sequence numbers.
2. Save logs with UTC host timestamps.
3. Plot LED or sensor data.
4. Add a handshake and firmware version response.

---

# Chapter 17: Robustness and Defensive Firmware

## Rules

- Initialize every variable.
- Validate every external input.
- Keep ISR code small.
- Bound every loop.
- Do not use `malloc()` for routine embedded work.
- Return errors; do not silently continue.
- Provide startup diagnostics.
- Treat watchdog reset as an unexpected event until proven otherwise.
- Never place the UART parser in an ISR.

## Project: fault monitor

Track:

```text
RX bytes
RX overflows
Unknown commands
Scheduler overruns
Watchdog resets
Sensor timeouts
EEPROM validation failures
```

Transmit a periodic health report:

```text
HEALTH rx=1234 ov=0 bad=2 overrun=0 reset=1 sensor=0
```

## Exercises

1. Inject corrupt UART bytes.
2. Repeat 1000 buffer operations.
3. Disconnect a sensor.
4. Fill the stack with deep calls.
5. Set watchdog enabled and verify a safe recovery.

---

# Chapter 18: Final Integrated Project - STC89 Instrument and Controller

## Hardware

- Onboard RX and TX LEDs
- P1.0 status LED
- P1.1 activity LED
- P1.2 button
- UART cable
- Optional P2 16x2 LCD
- Optional external ADC or DS18B20 sensor

## Firmware tasks

1. One-second uptime timer.
2. Debounced button input.
3. One cooperative scheduler.
4. UART command parser.
5. Ring buffer receive path.
6. Seven-segment or LCD status display.
7. Sensor sampling.
8. Watchdog refresh.
9. EEPROM settings.
10. Host health report.

## Commands

```text
LED ON
LED OFF
LED PERIOD 500
STATUS
SAMPLE
SAVE
RESET
HELP
```

## State machine

```text
BOOT -> RUN
RUN -> CALIBRATE on CALIBRATE command
CALIBRATE -> RUN on success or timeout
RUN -> SAVE on SAVE command
SAVE -> RUN
RUN -> FAULT on watchdog/sensor/system fault
FAULT -> RUN after RESET command
```

## Acceptance criteria

- Cold boot enters `BOOT`.
- UART responds within 500 ms.
- Debounce produces one edge per button press.
- Scheduler remains responsive with UART input.
- UART overrun count increments under overload.
- Invalid commands produce clear errors.
- LCD or LEDs indicate system state.
- Watchdog reset recovers to a known state.
- Sensor timeout does not block UART.
- Settings remain valid after power cycle.
- CPU does not use dynamic allocation.

## Final documentation

Deliver:

- System architecture diagram
- Hardware wiring table
- State diagram
- Memory map
- Task table
- Protocol specification
- `.ihx` build artifact
- Test log
- Known limitations

---

# Chapter 19: Modern Embedded Practices Added Beyond the Book

## Unit testing

Extract pure functions to host-compatible C:

- Button debounce
- Ring buffer
- Frame parser
- CRC/checksum
- Sensor filters

Use a host build with warnings:

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic tests/test_ring_buffer.c src/ring_buffer.c -o test_ring_buffer
./test_ring_buffer
```

## Static analysis

```bash
sudo apt install -y cppcheck
cppcheck --enable=warning,style,performance,portability --std=c11 .
```

## Build reproducibility

Create a `Makefile`:

```make
TARGET = uart_hello
SDCC = sdcc

build:
	mkdir -p build
	$(SDCC) -mmcs51 -o build/ $(TARGET).c

flash:
	.venv/bin/stcgal -p /dev/ttyUSB0 build/$(TARGET).ihx

clean:
	rm -rf build
```

## Source control

Track source and configuration. Do not commit virtual environments or generated `.ihx`, `.map`, `.lst`, `.mem`, or `.rel` files.

Example `.gitignore`:

```text
.venv/
build/
*.ihx
*.lk
*.lst
*.map
*.mem
*.rel
*.rst
*.sym
*.asm
```

## Security and safety additions

- No serial command should directly execute unsafe hardware actions.
- Validate every numeric range.
- Use watchdogs for stalls.
- Use interlocks for actuators.
- Document fail-safe behavior.
- Never assume a sensor reading is valid.
- Protect 5 V and 3.3 V interfaces with level compatibility.

---

# Suggested Schedule

| Week | Chapters | Outcome |
| --- | --- | --- |
| 1 | 1-3 | Toolchain and GPIO |
| 2 | 4-5 | LEDs and button input |
| 3 | 6-8 | Timers, interrupts, watchdog |
| 4 | 9-10 | UART protocol and ring buffers |
| 5 | 11-13 | Scheduler and displays |
| 6 | 14-15 | Sensors and EEPROM |
| 7 | 16-17 | Host tools and fault handling |
| 8 | 18-19 | Integrated project and verification |

---

# Reference Quick Sheet

## SDCC interrupt syntax

```c
void timer_isr(void) __interrupt(1) {
}
```

## SFR and bit syntax

```c
__sfr __at(0xE1) WDT_CONTR;
P1_2 = 1;
```

## Character memory classes

| Keyword | Meaning |
| --- | --- |
| `__code` | Flash/code-space constant |
| `__data` | Fast lower internal RAM |
| `__idata` | Upper/indirect internal RAM |
| `__xdata` | External or auxiliary XRAM |
| `__sfr` | Special function register |
| `__sbit` | Special-function bit |

## Electrical rules

- P3.0 and P3.1 are RXD and TXD.
- P3.0/P3.1 wiring must cross at the TTL cable.
- P0 is open-drain and needs pull-ups.
- LED polarity is active-low on the onboard LEDs.
- The USB programmer and bootloader cable must share ground.
- Use the 5 V rail carefully; no MCU pin should be raised above its rated voltage.

---

# References

## Primary Book

1. Michael J. Pont, *Embedded C*, Addison-Wesley Professional, 2001. ISBN-13: 978-0201795233.

## 8051 and STC

2. SDCC — Small Device C Compiler documentation: https://sdcc.sourceforge.net/doc/sdccman.pdf
3. STCmicro — official MCU documentation and product information: https://www.stcmicro.com/
4. stcgal — open-source STC ISP flash tool: https://github.com/grigorig/stcgal
5. Intel 8051 family architecture and instruction-set references, from the MCS-51 datasheet or a current manufacturer replacement.
6. STC89C52RC exact datasheet for the installed device: verify the chip's marking and datasheet variant before using STC-specific registers.

## Programming and Tools

7. Microsoft VS Code C/C++ extension documentation: https://code.visualstudio.com/docs/languages/cpp
8. Microsoft VS Code task configuration reference: https://code.visualstudio.com/docs/editor/tasks
9. pySerial documentation: https://pyserial.readthedocs.io/
10. Python serial miniterm: https://pyserial.readthedocs.io/en/latest/tools.html#module-serial.tools.miniterm
11. C99 standard library reference: https://en.cppreference.com/w/c
12. GNU Make manual: https://www.gnu.org/software/make/manual/
13. cppcheck documentation: https://cppcheck.sourceforge.io/

## Hardware and Interfacing

14. NXP/Hitachi-compatible HD44780 LCD controller documentation.
15. Dallas/Analog Devices DS18B20 datasheet for 1-Wire temperature sensing.
16. Microchip MCP3008 10-bit ADC datasheet for SPI analog acquisition.
17. The Linux kernel `pl2303` USB-to-serial driver documentation.
18. EIA-485 and RS-232 specifications or a modern level-shifter reference if the project grows beyond TTL UART.

## Design Practices

19. Barr, Michael, *Programming Embedded Systems*, O'Reilly, 1999.
20. Koopman, Philip, *Better Embedded System Software*, Drumnadrochit Education, 2010.
21. MISRA C:2023, The MISRA Consortium, for when the project becomes safety-critical.
22. ISO 26262 or IEC 61508 as applicable for automotive or functional-safety work; do not assume compliance from software style alone.

---

## End-of-Course Review

You are ready for a larger embedded project if you can:

- Explain every line of startup and interrupt code.
- Calculate UART and timer reload values.
- Detect and recover from missed and corrupt input.
- Protect shared variables.
- Avoid blocking tasks in a cooperative scheduler.
- Bound memory and stack use.
- Prove serial behavior with a host script.
- Reproduce builds from source.
- Document the fail-safe state.
