# ST libraries, downloaded at configure time. Together they match STM32Cube FW_F1 V1.8.7,
# the package selected in the .ioc. Pinned to commits because tags can be moved.
include(FetchContent)

set(ST_GITHUB https://github.com/STMicroelectronics)

FetchContent_Declare(hal_driver     # v1.1.9
    URL ${ST_GITHUB}/stm32f1xx-hal-driver/archive/7bda31007fdc1a3e45077cf151d137b4e8e38651.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_Declare(cmsis_device   # v4.3.4
    URL ${ST_GITHUB}/cmsis-device-f1/archive/49daecceeb4b251999a784995e8b8d714b59dbc2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_Declare(cmsis_core     # v5.4.0
    URL ${ST_GITHUB}/cmsis-core/archive/5f1091939bb72a564d3682a7a298928c12a13c5f.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_MakeAvailable(hal_driver cmsis_device cmsis_core)

# Modules not enabled in stm32f1xx_hal_conf.h compile to nothing.
file(GLOB HAL_SOURCES ${hal_driver_SOURCE_DIR}/Src/stm32f1xx_hal*.c)
list(FILTER HAL_SOURCES EXCLUDE REGEX "_template\\.c$")

set(ST_INCLUDE_DIRS
    ${hal_driver_SOURCE_DIR}/Inc
    ${cmsis_device_SOURCE_DIR}/Include
    ${cmsis_core_SOURCE_DIR}/Include)
