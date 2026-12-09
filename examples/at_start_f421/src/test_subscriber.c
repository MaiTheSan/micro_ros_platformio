#include "board.h"
#include "microros_uart.h"
#include <stdio.h>
#include <rcutils/allocator.h>
#include <rmw/init.h>
#include <rmw/qos_profiles.h>
#include <rmw/rmw.h>
#include <rmw_microros/rmw_microros.h>
#include <std_msgs/msg/int32.h>

volatile uint32_t test_messages;
volatile int32_t last_test_value;

static void receive_samples(rmw_subscription_t *sub, rmw_wait_set_t *wait_set)
{
    const rmw_time_t timeout = {.sec = 0, .nsec = 100000000};
    uint32_t last_check = board_ms();
    for (;;) {
        /* rmw_wait clears entries that were not ready. Restore the handle each time. */
        void *entry = sub->data;
        rmw_subscriptions_t subs = {.subscriber_count = 1, .subscribers = &entry};
        rmw_ret_t rc = rmw_wait(&subs, NULL, NULL, NULL, NULL, wait_set, &timeout);
        if (rc == RMW_RET_OK && entry) {
            bool taken = false;
            std_msgs__msg__Int32 msg;
            if (rmw_take(sub, &msg, &taken, NULL) != RMW_RET_OK) break;
            if (taken) {
                char line[32];
                snprintf(line, sizeof(line), "/test: %ld\r\n", (long)msg.data);
                board_monitor_print(line);
                last_test_value = msg.data;
                ++test_messages;
            }
        } else if (rc != RMW_RET_OK && rc != RMW_RET_TIMEOUT) {
            break;
        }
        if (board_ms() - last_check >= 2000) {
            if (rmw_uros_ping_agent(200, 2) != RMW_RET_OK) break;
            last_check = board_ms();
        }
    }
}

static void run_session(void)
{
    rmw_init_options_t options = rmw_get_zero_initialized_init_options();
    rmw_context_t context = rmw_get_zero_initialized_context();
    if (rmw_init_options_init(&options, rcutils_get_default_allocator()) != RMW_RET_OK) return;
    options.domain_id = F421_ROS_DOMAIN_ID;
    rmw_ret_t rc = rmw_init(&options, &context);
    rmw_init_options_fini(&options);
    if (rc != RMW_RET_OK) return;

    rmw_node_t *node = rmw_create_node(&context, "at32f421", "/");
    if (node) {
        rmw_qos_profile_t qos = rmw_qos_profile_sensor_data;
        qos.depth = 1;
        rmw_subscription_options_t sub_options = rmw_get_default_subscription_options();
        rmw_subscription_t *sub = rmw_create_subscription(
            node, ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32), "/test", &qos, &sub_options);
        if (sub) {
            rmw_wait_set_t *wait_set = rmw_create_wait_set(&context, 1);
            if (wait_set) {
                receive_samples(sub, wait_set);
                rmw_destroy_wait_set(wait_set);
            }
            rmw_destroy_subscription(node, sub);
        }
        rmw_destroy_node(node);
    }
    rmw_shutdown(&context);
}

int main(void)
{
    board_init(false);
    if (!microros_uart_init()) return 1;
    for (;;) {
        if (rmw_uros_ping_agent(250, 1) == RMW_RET_OK) run_session();
        uint32_t start = board_ms();
        while (board_ms() - start < 500) {}
    }
}
