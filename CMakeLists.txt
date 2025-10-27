# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(EXTRA_COMPONENT_DIRS 
    "$ENV{ESP32_COMPONENT_HOME}/AM312_pir_sensor"
    "$ENV{ESP32_COMPONENT_HOME}/linear_actuator"
    "$ENV{ESP32_COMPONENT_HOME}/buzzer"
)
project(kitty-despair-o-tron)
