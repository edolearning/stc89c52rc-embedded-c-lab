#include <8052.h>
#include <stdint.h>

void uart_init(void) {
    SCON = 0x50;        // Mode 1: 8-bit UART, variable baud rate, REN=1 (enable receive)
    TMOD &= 0x0F;       // Clear Timer 1 control bits (leave Timer 0 untouched)
    TMOD |= 0x20;       // Timer 1 Mode 2: 8-bit auto-reload
    TH1 = 0xFD;         // 9600 baud @ 11.0592 MHz (SMOD=0)
    TL1 = 0xFD;
    TR1 = 1;            // Start Timer 1
}

void uart_putc(char c) {
    SBUF = c;           // Load byte into transmit buffer
    while (!TI);        // Wait until transmission completes
    TI = 0;             // Must clear TI flag manually
}

void uart_puts(const char *str) {
    while (*str) {
        uart_putc(*str++);
    }
}

char uart_getc(void) {
    while (!RI);        // Wait until a byte arrives
    RI = 0;             // Must clear RI flag manually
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
            uart_puts("\r\n");  // Convert Enter key to CRLF
        } else {
            uart_putc(rx);      // Echo character back to terminal
        }
    }
}
