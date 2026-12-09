#include "board.h"
#include "microros_uart.h"
#include <rmw_microros/rmw_microros.h>

static bool open_port(struct uxrCustomTransport *transport)
{
    (void)transport;
    return true;
}

static bool close_port(struct uxrCustomTransport *transport)
{
    (void)transport;
    return true;
}

static size_t send_bytes(struct uxrCustomTransport *t, const uint8_t *buf,
                         size_t len, uint8_t *err)
{
    (void)t;
    return board_write(buf, len, err);
}

static size_t read_bytes(struct uxrCustomTransport *t, uint8_t *buf,
                         size_t len, int timeout, uint8_t *err)
{
    (void)t;
    return board_read(buf, len, timeout, err);
}

bool microros_uart_init(void)
{
    return rmw_uros_set_custom_transport(true, NULL, open_port, close_port,
                                         send_bytes, read_bytes) == RMW_RET_OK;
}
