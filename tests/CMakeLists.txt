# Host tests of App/Logic, built with the PC compiler:
#   cmake -S tests -B build/tests && cmake --build build/tests --config Debug
#   ctest --test-dir build/tests -C Debug --output-on-failure
cmake_minimum_required(VERSION 3.22)
project(PreAmpTests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
enable_testing()

set(LOGIC ${CMAKE_CURRENT_SOURCE_DIR}/../App/Logic)
add_executable(logic_tests logic_tests.cpp
    ${LOGIC}/AppleRemote.cpp ${LOGIC}/Preamp.cpp ${LOGIC}/RelaySequencer.cpp)
target_include_directories(logic_tests PRIVATE ${LOGIC})

foreach(name volume_steps spin_speed inputs remote_frames remote_repeat transitions
        fast_spin input_switch input_return mute mute_button remote_volume power remote_power save
        wake_steps bus_traffic sleep)
    add_test(NAME ${name} COMMAND logic_tests ${name})
endforeach()
