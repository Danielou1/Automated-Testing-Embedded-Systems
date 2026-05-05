#include "unity.h"

void register_tests(void);
void register_hooks(void);

int main(void)
{
    UNITY_BEGIN();
    register_hooks();
    register_tests();
    return UNITY_END();
}