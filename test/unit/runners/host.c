#include "unity.h"

void register_tests(void);

int main(void)
{
    UNITY_BEGIN();
    register_tests();
    return UNITY_END();
}