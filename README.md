# Kitty Despair-o-Tron

## Abstract

Keeps the cats off the counter by controlling a linear actuator to "actuate" a can of computer
duster when they are detected by an IR sensor. 

Now multithreaded!

## Dependencies

- Espressif IoT Development Framework [esp-idf](https://github.com/espressif/esp-idf), installed
  and loaded
- `linear_actuator` and `AM312_pir_sensor` (and optionally, `buzzer`)
  [components](https://github.com/ezulo/esp32_components)
- The physical components: ESP-WROOM-32 controller, linear actuator, AM312 PIR sensor, and Piezo
  buzzer
- Compressed air can and housing

## Wiring Diagram
TBD

## Build
`idf.py build`

## Running
Assuming your serial port udev rules / permissions are set up correctly:

`idf.py flash`

