#include "hal_gpio_mock.h"

#include <stddef.h>

#include "hw_mock.h"

static GPIO_TypeDef *last_gpio_port;
static GPIO_InitTypeDef last_gpio_init;

void hal_gpio_mock_reset(void)
{
    last_gpio_port = NULL;
    last_gpio_init = (GPIO_InitTypeDef){0};
}

GPIO_TypeDef *hal_gpio_mock_last_port(void)
{
    return last_gpio_port;
}

const GPIO_InitTypeDef *hal_gpio_mock_last_init(void)
{
    return &last_gpio_init;
}

void __real_HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init);

void __wrap_HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    if (hw_mock_is_enabled()) {
        last_gpio_port = GPIOx;
        last_gpio_init = *GPIO_Init;
        return;
    }

    __real_HAL_GPIO_Init(GPIOx, GPIO_Init);
}
