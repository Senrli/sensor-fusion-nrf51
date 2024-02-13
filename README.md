# Curb Strike Sensor Module

The curb strike sensor is based on nRF51822 BLE MCU, enabling connection to BLE Gateway to be able to forward events to the backend server.

## How to initialize the repo
* Clone the repo
* Init the Git submodule

## How to update the git submodule when it is changed
* Run `git submodule update --remote --merge` to update

## Some pointers to take note
* Due to the softdevice being used, blocking calls are not always possible, and will end up in all sorts of weird issues. See [this thread](https://devzone.nordicsemi.com/f/nordic-q-a/48249/blocking-non-blocking-operations-on-twi) for more information.

## What is working
* Serial write
* HX710B pressure sensor

## What is not fully functional
* I2C read and write to SSD1306 display

## What does not work yet
* BLE message sending