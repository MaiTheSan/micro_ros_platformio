#include "board.h"
#include "microros_uart.h"
#include <rmw_microros/rmw_microros.h>

volatile uint32_t agent_replies, agent_timeouts;

int main(void)
{
    board_init(true);
    if (!microros_uart_init()) return 1;
    for (;;) {
        if (rmw_uros_ping_agent(250, 1) == RMW_RET_OK) ++agent_replies;
        else ++agent_timeouts;
        uint32_t start = board_ms();
        while (board_ms() - start < 500) {}
    }
}
