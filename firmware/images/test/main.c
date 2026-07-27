/**
 * @file main.c
 * @brief Provide the YiECG manufacturing and board-test image entry.
 * @author Don
 * @date 2026-07-27
 * @version 1.0.0
 */

#include "main.h"

#include "yi_device.h"
#include "yi_generated.h"
#include "yi_led.h"
#include "yi_soft_timer.h"
#include "yi_system.h"

/** @brief Periodic timer used as the board-test heartbeat. */
static yi_soft_timer_t test_heartbeat_timer;

/**
 * @brief Toggle the test LED when the heartbeat timer expires.
 * @param timer Timer that invoked the callback.
 * @param user_data LED device supplied during timer initialization.
 */
static void test_heartbeat_expired(yi_soft_timer_t *timer, void *user_data)
{
    (void)timer;
    (void)yi_led_toggle((yi_device_t *)user_data);
}

/**
 * @brief Initialize common devices and run the non-destructive board test.
 * @return This function does not return during normal operation.
 */
int main(void)
{
    /** LED device used to expose test-image liveness. */
    yi_device_t *test_led;

    if ((yi_system_init() != 0) || (yi_device_init_all() != 0))
    {
        Error_Handler();
    }

    test_led = YI_DT_GET(LED0);
    yi_soft_timer_init(&test_heartbeat_timer, test_heartbeat_expired, test_led);
    if (yi_soft_timer_start(&test_heartbeat_timer, 500U, 500U) != 0)
    {
        Error_Handler();
    }

    for (;;)
    {
        yi_soft_timer_process();
    }
}

/**
 * @brief Enter a fail-safe state with interrupts disabled.
 */
void Error_Handler(void)
{
    yi_system_irq_lock();
    for (;;)
    {
    }
}

#ifdef USE_FULL_ASSERT
/**
 * @brief Handle a HAL full-assert failure.
 * @param file Source file that raised the assertion.
 * @param line Source line that raised the assertion.
 */
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    (void)line;
}
#endif
