# =============================================================================
# External Dependencies for target unit tests (FetchContent)
# =============================================================================
# All third-party dependencies are fetched at configure time via FetchContent.
# Each dependency uses GIT_SHALLOW TRUE to minimise clone time.
#
# Dependencies:
#   1. STM32F4xx HAL     – ST Hardware Abstraction Layer drivers
#   2. CMSIS Device F4   – ARM CMSIS device headers for STM32F4
# =============================================================================

include(FetchContent)

# ---------------------------------------------------------------------------
# 1. STM32F4xx HAL Driver
# ---------------------------------------------------------------------------
FetchContent_Declare(
    stm32f4xx_hal_driver
    GIT_REPOSITORY https://github.com/STMicroelectronics/stm32f4xx-hal-driver.git
    GIT_TAG        v1.8.3
    GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# 2a. CMSIS Core (ARM CMSIS_5 – provides core_cm4.h etc.)
# ---------------------------------------------------------------------------
FetchContent_Declare(
    cmsis_core
    GIT_REPOSITORY https://github.com/ARM-software/CMSIS_5.git
    GIT_TAG        5.9.0
    GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# 2b. CMSIS Device F4
# ---------------------------------------------------------------------------
FetchContent_Declare(
    cmsis_device_f4
    GIT_REPOSITORY https://github.com/STMicroelectronics/cmsis-device-f4.git
    GIT_TAG        v2.6.9
    GIT_SHALLOW    TRUE
)

# ---------------------------------------------------------------------------
# Make all dependencies available
# ---------------------------------------------------------------------------
FetchContent_MakeAvailable(
    stm32f4xx_hal_driver
    cmsis_core
    cmsis_device_f4
)
