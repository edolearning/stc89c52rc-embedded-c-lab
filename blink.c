#include <8052.h>

void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 115; j++);
}

void main(void) {
    while (1) {
        P1 = 0x00;
        P2 = 0x00;
        P3_0 = 0; // RX LED ON
        P3_1 = 0; // TX LED ON
        delay_ms(500);

        P1 = 0xFF;
        P2 = 0xFF;
        P3_0 = 1; // RX LED OFF
        P3_1 = 1; // TX LED OFF
        delay_ms(500);
    }
}
