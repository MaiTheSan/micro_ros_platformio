#include "board.h"
#include "at32f421.h"

/* SWD-visible counters allow diagnosis even with no host serial port. */
volatile uint32_t tx_complete, idle_timeouts, echoed_bytes, uart_errors;

int main(void)
{
    static const uint8_t banner[] = "AT-START-F421 USART2 ready\r\n";
    uint8_t data[64], error;
    board_init(true);
    if (board_write(banner, sizeof(banner) - 1, &error) == sizeof(banner) - 1) {
        uint32_t start = board_ms();
        while (!usart_flag_get(USART2, USART_TDC_FLAG) && board_ms() - start < 10) {}
        tx_complete = usart_flag_get(USART2, USART_TDC_FLAG) == SET;
    }
    for (;;) {
        size_t n = board_read(data, sizeof(data), 20, &error);
        if (error) ++uart_errors;
        else if (!n) ++idle_timeouts;
        else {
            echoed_bytes += board_write(data, n, &error);
            if (error) ++uart_errors;
        }
    }
}
