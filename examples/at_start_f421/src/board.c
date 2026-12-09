#include "board.h"
#include "at32f421.h"
#include <time.h>

static volatile uint64_t ticks;
static uint8_t rx[256];
static volatile uint8_t head, tail;
static volatile uint8_t rx_fault;
static bool mirror_rx;

/* The selected application supplies raw RX bytes or decoded text to the VCP. */
static uint8_t monitor_tx[256];
static volatile uint8_t monitor_head, monitor_tail;
volatile uint32_t monitor_dropped_bytes;

void USART1_IRQHandler(void)
{
    if (monitor_tail == monitor_head) {
        usart_interrupt_enable(USART1, USART_TDBE_INT, FALSE);
        return;
    }
    usart_data_transmit(USART1, monitor_tx[monitor_tail++]);
}

static void monitor_rx_byte(uint8_t byte)
{
    uint8_t next = (uint8_t)(monitor_head + 1);
    if (next == monitor_tail) {
        ++monitor_dropped_bytes;
        return;
    }
    monitor_tx[monitor_head] = byte;
    __DMB();
    monitor_head = next;
    usart_interrupt_enable(USART1, USART_TDBE_INT, TRUE);
}

/* Used by the text monitor, with the raw RX mirror disabled. */
void board_monitor_print(const char *text)
{
    while (*text) {
        while ((uint8_t)(monitor_head + 1) == monitor_tail) {}
        monitor_rx_byte((uint8_t)*text++);
    }
}

void SysTick_Handler(void)
{
    ++ticks;
}

uint32_t board_ms(void)
{
    return (uint32_t)ticks;
}

int clock_gettime(clockid_t id, struct timespec *ts)
{
    (void)id;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    uint64_t ms = ticks;
    __set_PRIMASK(mask);
    ts->tv_sec = ms / 1000;
    ts->tv_nsec = (ms % 1000) * 1000000L;
    return 0;
}

void USART2_IRQHandler(void)
{
    uint32_t flags = USART2->sts;
    uint8_t byte = USART2->dt; /* Reading STS then DT also clears line errors. */
    uint8_t next = (uint8_t)(head + 1);
    if (flags & (USART_ROERR_FLAG | USART_FERR_FLAG | USART_NERR_FLAG |
                 USART_PERR_FLAG)) {
        rx_fault = 1;
    } else if (flags & USART_RDBF_FLAG) {
        if (mirror_rx) monitor_rx_byte(byte);
        if (next == tail) {
            rx_fault = 1;
            return;
        }
        rx[head] = byte;
        __DMB();
        head = next;
    }
}

void board_init(bool mirror_received_bytes)
{
    mirror_rx = mirror_received_bytes;
    system_core_clock_update();
    SysTick_Config(system_core_clock / 1000U);
    crm_periph_clock_enable(CRM_GPIOA_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_USART1_PERIPH_CLOCK, TRUE);
    crm_periph_clock_enable(CRM_USART2_PERIPH_CLOCK, TRUE);
    gpio_init_type pins;
    gpio_default_para_init(&pins);
    pins.gpio_mode = GPIO_MODE_MUX;
    pins.gpio_pull = GPIO_PULL_UP;
    pins.gpio_pins = GPIO_PINS_2 | GPIO_PINS_3 | GPIO_PINS_9;
    gpio_init(GPIOA, &pins);
    gpio_pin_mux_config(GPIOA, GPIO_PINS_SOURCE2, GPIO_MUX_1);
    gpio_pin_mux_config(GPIOA, GPIO_PINS_SOURCE3, GPIO_MUX_1);
    gpio_pin_mux_config(GPIOA, GPIO_PINS_SOURCE9, GPIO_MUX_1);
    usart_init(USART1, 115200, USART_DATA_8BITS, USART_STOP_1_BIT);
    usart_transmitter_enable(USART1, TRUE);
    usart_enable(USART1, TRUE);
    NVIC_EnableIRQ(USART1_IRQn);
    usart_init(USART2, 115200, USART_DATA_8BITS, USART_STOP_1_BIT);
    usart_transmitter_enable(USART2, TRUE);
    usart_receiver_enable(USART2, TRUE);
    usart_interrupt_enable(USART2, USART_RDBF_INT, TRUE);
    NVIC_EnableIRQ(USART2_IRQn);
    usart_enable(USART2, TRUE);
}

size_t board_write(const uint8_t *data, size_t size, uint8_t *error)
{
    *error = 0;
    for (size_t i = 0; i < size; ++i) {
        uint32_t start = board_ms();
        while (usart_flag_get(USART2, USART_TDBE_FLAG) == RESET) {
            if (board_ms() - start >= 10) {
                *error = 1;
                return i;
            }
        }
        usart_data_transmit(USART2, data[i]);
    }
    return size;
}

size_t board_read(uint8_t *data, size_t size, int timeout_ms, uint8_t *error)
{
    uint32_t start = board_ms();
    *error = 0;
    if (!size) return 0;
    do {
        if (rx_fault) {
            NVIC_DisableIRQ(USART2_IRQn);
            tail = head;
            rx_fault = 0;
            NVIC_EnableIRQ(USART2_IRQn);
            *error = 1;
            return 0;
        }
        size_t n = 0;
        while (n < size && tail != head) {
            data[n++] = rx[tail];
            __DMB();
            ++tail;
        }
        if (n) return n;
    } while (timeout_ms > 0 && board_ms() - start < (uint32_t)timeout_ms);
    return 0;
}
