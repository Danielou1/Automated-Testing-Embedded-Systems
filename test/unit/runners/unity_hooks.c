#include "unity_hooks.h"
#include <stddef.h>

static void (*active_setUp)(void) = NULL;
static void (*active_tearDown)(void) = NULL;

/**
 * @brief Sets the Unity test hooks for setUp and tearDown functions.
 * @param setUpFn Pointer to the setUp function to be called before each test.
 * @param tearDownFn Pointer to the tearDown function to be called after each test.
 * @note This function allows dynamic registration of setUp and tearDown hooks, 
 *       enabling flexible test configurations. The registered hooks will be called by Unity before and after each test, respectively.
 */
void unity_set_hooks(void (*setUpFn)(void), void (*tearDownFn)(void))
{
    active_setUp = setUpFn;
    active_tearDown = tearDownFn;
}

/**
 * @brief Unity's setUp function called before each test. It calls the registered setUp hook if it is not NULL.
 * @note This function is required by Unity and will be called automatically before each test. 
 *       It checks if a setUp hook has been registered and calls it if available, allowing for test-specific setup
 */
void setUp(void)
{
    if (active_setUp != NULL) {
        active_setUp();
    }
}

/**
 * @brief Unity's tearDown function called after each test. It calls the registered tearDown hook if it is not NULL.
 * @note This function is required by Unity and will be called automatically after each test. 
 *       It checks if a tearDown hook has been registered and calls it if available, allowing for test-specific cleanup.
 */
void tearDown(void)
{
    if (active_tearDown != NULL) {
        active_tearDown();
    }
}