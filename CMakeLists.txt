cmake_minimum_required(VERSION 3.22)
project(PreAmpControler LANGUAGES C CXX ASM)

if(NOT CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "Use a preset: cmake --preset Debug (host tests are in tests/)")
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/st-libraries.cmake)

# CubeMX output. Globbed so that regenerating from the .ioc needs no edits here.
file(GLOB CUBE_SOURCES CONFIGURE_DEPENDS
    Core/Src/*.c
    Core/Startup/*.s)

add_executable(${PROJECT_NAME}
    ${CUBE_SOURCES}
    ${HAL_SOURCES}
    App/App.cpp
    App/Hal/Eeprom.cpp
    App/Hal/IrReceiver.cpp
    App/Hal/Sleep.cpp
    App/Logic/AppleRemote.cpp
    App/Logic/Preamp.cpp
    App/Logic/RelaySequencer.cpp)

target_include_directories(${PROJECT_NAME} PRIVATE App App/Hal App/Logic Core/Inc)
target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE ${ST_INCLUDE_DIRS})

target_compile_definitions(${PROJECT_NAME} PRIVATE
    USE_HAL_DRIVER STM32F103xB $<$<CONFIG:Debug>:DEBUG>)

target_compile_options(${PROJECT_NAME} PRIVATE
    -ffunction-sections -fdata-sections -Wall
    $<$<CONFIG:Debug>:-Og -g3>
    $<$<CONFIG:Release>:-Os -g>
    $<$<COMPILE_LANGUAGE:CXX>:-Wextra -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-use-cxa-atexit>)

set(LINKER_SCRIPT ${CMAKE_SOURCE_DIR}/STM32F103C8TX_FLASH.ld)
set_target_properties(${PROJECT_NAME} PROPERTIES LINK_DEPENDS ${LINKER_SCRIPT})
target_link_options(${PROJECT_NAME} PRIVATE
    -T${LINKER_SCRIPT}
    --specs=nano.specs --specs=nosys.specs
    -Wl,--gc-sections -Wl,--no-warn-rwx-segments
    -Wl,-Map=${PROJECT_NAME}.map -Wl,--print-memory-usage)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>)

add_custom_target(flash
    COMMAND STM32_Programmer_CLI -c port=SWD mode=UR -w $<TARGET_FILE:${PROJECT_NAME}> -v -rst
    DEPENDS ${PROJECT_NAME}
    USES_TERMINAL)
