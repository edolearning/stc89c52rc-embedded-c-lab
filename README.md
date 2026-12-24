# STC89C52RC Hands-On Embedded C Laboratory

A hands-on course and reference workspace for learning embedded C on an STC89C52RC board using SDCC, Ubuntu, VS Code, and a PL2303HX USB-to-TTL programmer.

## Contents

- [Hands-on guide](EMBEDDED_C_HANDS_ON_GUIDE.md) - 19-chapter practical curriculum based on embedded-C concepts associated with Michael J. Pont's *Embedded C*.
- [Hardware and environment handoff](HANDOFF.md) - wiring, toolchain, VS Code configuration, and starter programs.
- [Architecture guide](STC89C52RC_architecture_guide.md) - concise STC89C52RC architecture reference.
- [Blink example](blink.c)
- [UART echo example](uart_hello.c)
- [VS Code configuration](.vscode/)

Generated build files, virtual environments, PDFs, and local configuration are intentionally excluded.

## Requirements

- Ubuntu Linux
- SDCC
- Python 3 with `venv`
- VS Code
- STC89C52RC development board
- 11.0592 MHz crystal
- PL2303HX USB-to-TTL cable

Install the toolchain:

```bash
sudo apt update
sudo apt install -y python3-venv python3-pip sdcc
python3 -m venv .venv
source .venv/bin/activate
pip install stcgal pyserial
```

## Hardware warning

The board's built-in USB port supplies power only; it is not a USB-to-serial programmer. Cross the serial lines:

| Cable | MCU |
| --- | --- |
| TXD | P3.0 / RXD |
| RXD | P3.1 / TXD |
| GND | GND |

Power-cycle the board to enter the STC bootloader. Pressing reset alone does not trigger flashing.

## Build and flash

```bash
mkdir -p build
sdcc -mmcs51 -o build/blink.ihx blink.c
.venv/bin/stcgal -p /dev/ttyUSB0 build/blink.ihx
```

Open **Ctrl+Shift+B** in VS Code to use the configured build tasks.

## Safety and use

This repository is for education and experimentation. Verify pin assignments, voltage levels, LED current, supply capacity, and datasheets before connecting external hardware. Do not connect this board to mains voltage or hazardous equipment.

## Disclaimer

See [DISCLAIMER.md](DISCLAIMER.md).

## License

Source and documentation are available under the [MIT License](LICENSE).
