#ifndef HW_MOCK_H
#define HW_MOCK_H

#include <stdbool.h>

void hw_mock_reset(void);
void hw_mock_enable(void);
void hw_mock_disable(void);
bool hw_mock_is_enabled(void);

#endif
