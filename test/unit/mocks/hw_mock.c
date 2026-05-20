#include "hw_mock.h"

#include "hw_mock_private.h"

static bool mock_enabled;

void hw_mock_reset(void)
{
    hal_gpio_mock_reset();
    hal_uart_mock_reset();
    hal_tim_mock_reset();
}

void hw_mock_enable(void)
{
    mock_enabled = true;
}

void hw_mock_disable(void)
{
    mock_enabled = false;
}

bool hw_mock_is_enabled(void)
{
    return mock_enabled;
}
