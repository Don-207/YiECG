/**
 * @file main.c
 * @brief Provide the safe placeholder entry for the YiECG bootloader image.
 * @author Don
 * @date 2026-07-27
 * @version 1.0.0
 */

#include "main.h"

#include "yi_device.h"
#include "yi_system.h"

/**
 * @brief Initialize the platform and wait for the boot update state machine.
 * @return This function does not return during normal operation.
 *
 * @note The update and application-jump policies are intentionally not enabled
 *       until the product flash partition and rollback policy are finalized.
 */
int main(void)
{
    if ((yi_system_init() != 0) || (yi_device_init_all() != 0))
    {
        Error_Handler();
    }

    for (;;)
    {
        /* Reserved for the verified boot/update state machine. */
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
