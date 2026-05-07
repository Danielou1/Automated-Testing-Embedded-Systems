#include "unity_hooks.h"
#include <stddef.h>

static void (*active_setUp)(void) = NULL;
static void (*active_tearDown)(void) = NULL;

void unity_set_hooks(void (*setUpFn)(void), void (*tearDownFn)(void))
{
    active_setUp = setUpFn;
    active_tearDown = tearDownFn;
}

void setUp(void)
{
    if (active_setUp != NULL) {
        active_setUp();
    }
}

void tearDown(void)
{
    if (active_tearDown != NULL) {
        active_tearDown();
    }
}