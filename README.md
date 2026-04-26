# IMU (LSM6DSO) BLE Broadcaster on Zephyr RTOS

## Overview

This project demonstrates how to interface with an LSM6DSO Inertial Measurement Unit (IMU) sensor over I2C and broadcast its accelerometer and gyroscope data using Bluetooth Low Energy (BLE) advertising packets. The application runs on the Zephyr RTOS.

The device configures itself as a non-connectable BLE broadcaster. It periodically samples sensor data at a defined rate, prints the formatted values to the console, and updates the BLE advertising packet with the latest raw sensor readings. This allows any nearby BLE central device to receive a real-time stream of motion data without needing to establish a connection.

## Features

*   **IMU Integration:** Interfaces with the STMicroelectronics LSM6DSO 6-axis IMU.
*   **I2C Communication:** Uses the Zephyr I2C driver to communicate with the sensor.
*   **Sensor Data Fetching:** Reads raw accelerometer and gyroscope data for all three axes (X, Y, Z).
*   **Data Conversion:** Converts raw sensor data to physical units (g for acceleration, dps for degrees per second).
*   **Console Output:** Prints the human-readable sensor data to the console.
*   **BLE Broadcasting:** Operates as a non-connectable BLE peripheral.
*   **Custom Advertising Data:** Broadcasts sensor data within custom manufacturer-specific advertising packets.
*   **Real-time Data Streaming:** Updates the advertising data at a fixed rate (2 Hz by default) to provide a stream of sensor readings.

## How it Works

The application logic is divided into sensor handling and Bluetooth communication.

### 1. Device Tree Configuration

The I2C peripheral to which the LSM6DSO is connected must be defined in the board's devicetree. The application specifically looks for the nodelabel `i2c30`.

```c
// I2C device
const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c30));
```

You may need an overlay file for your specific board to correctly define the I2C bus and the sensor on that bus.

### 2. Sensor Initialization (`lsm6dso.c`)

The `lsm6dso.c` file contains the driver logic for the IMU.

1.  **Setup (`lsm6dso_setup`)**:
    *   Verifies the I2C communication by reading the `WHO_AM_I` register and checking it against the expected value (`0x6A`).
    *   Configures the accelerometer via the `REG_CTRL1_XL` register to operate in high-performance mode with a 2G full-scale range and a 104 Hz Output Data Rate (ODR).
    *   Configures the gyroscope via the `REG_CTRL2_G` register to operate in high-performance mode with a 250 dps full-scale range and a 104 Hz ODR.

2.  **Data Fetching (`lsm6dso_fetch_raw_data`)**:
    *   Performs an I2C burst read to get the 12 bytes of raw data for both the accelerometer and gyroscope.
    *   Stores this data in the `lsm6dso_data` struct, which is a packed struct containing two 3-element arrays of `int16_t`.

### 3. Bluetooth LE Broadcasting (`main.c`)

1.  **Initialization**: The Bluetooth stack is initialized and enabled via `bt_enable()`.

2.  **Advertising Packet Structure**: The application defines a set of advertising data structures. The key part is the manufacturer data.
    *   **Flags**: Standard LE General Discoverable and BR/EDR not supported.
    *   **Complete Name**: "IMU".
    *   **Manufacturer Data**: This field is used to broadcast the sensor readings. It is structured as follows:
        *   **Company ID**: A 2-byte custom company ID (`0xABFF`).
        *   **Payload**: The raw, packed `lsm6dso_data` struct (12 bytes).

    ```c
    // ble_data is used in the advertising packet
    uint8_t ble_data[2 + sizeof(data)];

    static const struct bt_data ad[] = {
        BT_DATA(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR, sizeof(uint8_t)),
        BT_DATA(BT_DATA_NAME_COMPLETE, "IMU", 3),
        BT_DATA(BT_DATA_MANUFACTURER_DATA, ble_data, sizeof(ble_data))
    };
    ```

### 4. Main Loop

The `main` function enters an infinite loop that orchestrates the sampling and broadcasting.

1.  **Fetch Data**: Calls `lsm6dso_fetch_raw_data()` to get the latest sensor readings.
2.  **Print Data**: Calls `print_lsm6dso_data()` to display the converted, human-readable values on the console.
3.  **Update BLE Packet**: The `ble_data` buffer is updated with the custom company ID and the new raw sensor data.
4.  **Update Advertising**: `bt_le_adv_update_data()` is called to push the new data to the Bluetooth controller, which will use it in subsequent advertising events.
5.  **Timing Control**: The loop calculates the time spent on fetching and processing. It then sleeps for the remaining portion of the sampling interval (`500ms`) to maintain a consistent 2 Hz sampling rate.

## Hardware & Software Requirements

### Hardware

*   A Zephyr-supported development board with BLE capabilities.
*   An LSM6DSO IMU sensor.
*   An I2C connection between the board and the sensor.

### Software

*   Zephyr RTOS
*   Zephyr SDK

## How to Use

### Building and Flashing

1.  Clone the project into your Zephyr workspace.
2.  Ensure your board's devicetree file or an overlay file correctly configures the I2C bus and the LSM6DSO sensor at the `i2c30` nodelabel.
3.  Build and flash the application using `west`:
    ```sh
    west build -b your_board_name
    west flash
    ```

### Viewing the Output

1.  **Console**: Connect to your board's serial console (e.g., using `west espressif monitor` or a serial terminal). You will see the formatted accelerometer and gyroscope data printed every 500ms.

2.  **BLE Scanner**:
    *   Use a BLE scanner application on your smartphone or computer (e.g., nRF Connect for Mobile).
    *   Start scanning for devices.
    *   Look for a device named **"IMU"**.
    *   Select the device and inspect its advertising packets. You will find a "Manufacturer Specific Data" field.
    *   The raw data in this field corresponds to the packed `lsm6dso_data` struct. You can parse this data on the receiving end to get the real-time motion information.

## Code Structure

```
.
├── prj.conf              # Project configuration for Zephyr kernel
└── src
    ├── main.c            # Main application logic, BLE handling, and main loop
    ├── lsm6dso.c         # Driver implementation for the LSM6DSO sensor
    └── lsm6dso.h         # Header file for the LSM6DSO driver
```