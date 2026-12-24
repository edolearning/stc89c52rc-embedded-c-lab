#include <8052.h>
#include <stdint.h>

void delay_ms(uint16_t ms) {
    uint16_t i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 115; j++);
}

void uart_init(void) {
    P3_0 = 1;           // Ensure RXD pin weak pull-up is enabled
    P3_1 = 1;           // Ensure TXD pin is idle high
    SCON = 0x50;        // Mode 1: 8-bit UART, variable baud rate, REN=1
    RI = 0;             // Clear any receive flag left after reset
    TI = 0;             // Clear any transmit flag left after reset
    PCON &= 0x7F;       // SMOD = 0
    TMOD &= 0x0F;       // Clear Timer 1 bits
    TMOD |= 0x20;       // Timer 1 Mode 2: 8-bit auto-reload
    TH1 = 0xFD;         // 9600 baud @ 11.0592 MHz
    TL1 = 0xFD;
    TR1 = 1;            // Start Timer 1
}

void uart_putc(char c) {
    TI = 0;
    SBUF = c;
    while (!TI);
    TI = 0;
}

void uart_puts(const char *str) {
    while (*str) {
        uart_putc(*str++);
    }
}

uint8_t uart_getc(void) {
    uint8_t c;

    while (!RI);
    c = SBUF;
    RI = 0;
    return c;
}

void main(void) {
    uint8_t rx;
    uint8_t previous_was_cr = 0;

    delay_ms(500);      // Let power & USB-TTL settle after cold boot
    uart_init();

    uart_puts("\r\nHello from STC89C52RC @ 9600 baud!\r\n");
    uart_puts("Type anything to echo back:\r\n");

    while (1) {
        rx = uart_getc();

        if (rx >= 0x20 && rx <= 0x7E) {
            uart_putc(rx);
            previous_was_cr = 0;
        } else if (rx == '\r') {
            uart_puts("\r\n");
            previous_was_cr = 1;
        } else if (rx == '\n') {
            if (!previous_was_cr) {
                uart_puts("\r\n");
            }
            previous_was_cr = 0;
        }
    }
}
