# BGM220 LE Coded PHY Broadcaster with Light 5 Sensor

This repository contains the source code for a **Bluetooth Low Energy (BLE)** broadcaster project. The application reads ambient light data from a **Mikroe Light 5 Click Board** (based on the **OPT4041** sensor) and broadcasts the measurements using long-range **Bluetooth LE Coded PHY (125k)**.

The codebase was originally adapted from the Silicon Labs "Bluetooth SoC-Empty" example and integrates Mikroe's Light 5 driver example code.

## 🛠️ Hardware Requirements

To run this project, you will need the following hardware:
* **Target Board:** [Silicon Labs BGM220 Explorer Kit Board](https://www.silabs.com/development-tools/wireless/bluetooth/bgm220-explorer-kit?tab=overview) (BRD4314A Rev A02).  
* **Target Device:** BGM220PC22HNA.
* **Sensor Board:** [Mikroe Light 5 Dual Channel ALS Sensor Click Board](https://www.mikroe.com/light-5-click?srsltid=AfmBOoop1XgCadrV1i92NWbfyk7xuCcWYnmhWIwy0sFy6xC_IhM5RB-7). 

## 💻 Software Requirements
* **IDE:** [Simplicity Studio 6](https://www.silabs.com/software-and-tools/simplicity-studio?tab=overview) & [Simplicity Studio for VS Code Extension](https://marketplace.visualstudio.com/items?itemName=SiLabs.siliconLabsSupportExtension)

## ✨ Key Features
* **Extended Advertising:** Utilizes the BLE Extended Advertiser API for non-connectable broadcasting.
* **LE Coded PHY:** Configured to broadcast over the long-range LE Coded PHY (125k).
* **Advertising Interval:** The advertising interval is configured to 100ms (value 160).  
* **Periodic Sensor Sampling:** A sleep timer is implemented to trigger sensor readings every 1000 ms via an external signal to the main BLE event loop.
* **Sensor Interfacing:** Communicates with the Light 5 Click board via I2C at the slave address `0x45` (`LIGHT5_DEVICE_ADDRESS_1`).

## 🔌 Hardware Configuration
The project utilizes specific peripheral configurations to interface with the sensor:
* **I2C Interface:** The sensor uses the I2C1 peripheral mapped to the mikroBUS interface.
* **SCL Pin:** PD02.
* **SDA Pin:** PD03.

## 🔨 Project Setup
1. Create a new "Bluetooth - SoC-Empty" project in Simplicity Studio 6.
2. Open the `.slcp` project configuration file.
3. Navigate to **Software Components**.
4. **CRITICAL:** Search for and **Install** the `Extended Advertiser` component.
5. Search for and **Uninstall** the `Legacy Advertiser` component to save flash memory.
6. **CRITICAL:** Search for and **Install** the `I2CSPM` component. Name it `mikrobus` and configure it as `I2C1` with pin `PD02` as SCL and `PD03` as SDA.
7. Search for and **Install** the `UARTDRV USART` component.
8. Search for and **Install** the `IO Stream`, `IO Stream: Retarget STDIO`, `IO Stream: STDLIB Configuration` components.
9. **CRITICAL:** edit `cmake_gcc/CMakeLists.txt`:
    ```cmake
        add_executable(bgm220_le_coded_phy_light5
            ../light5.c
        )
        target_link_options(bgm220_le_coded_phy_light5 PUBLIC
            "-u_printf_float"
        )
    ```

10. Replace the default `app.c` with the `app.c` provided in this repository. Also add the `light5.c` and `light5.h` files from this repository.
11. Plug the Mikroe Light 5 Click board into the mikrobus header pins on the BGM220.
12. Build the project and flash the binary to the BGM220.
13. **Optional:** Use [Serial Monitor](https://marketplace.visualstudio.com/items?itemName=ms-vscode.vscode-serial-monitor) vscode entension to view status and light values.
14. Disconnect USB and power the BGM22O with **regulated** 3.3V supply connected to VMCU and GND pins.
15. **Optional:** Confirm broadcasting with NRF Connect on Android phone that supports Coded PHY.


## 📡 Custom Advertising Payload
The device broadcasts a custom 24-byte advertising payload containing the local name and manufacturer-specific data (Lux and Wide Band measurements).


| Byte Index            | Length            | Type          | Description   | Data/Value |
|-----------------------|-------------------|---------------|---------------|------------|
| 0-2      | 2 bytes  | `0x01` (Flags)  | Discoverability mode | `0x06` (General Discoverable, BR/EDR not supported) |
|3-11 | 8 bytes | `0x09` (Local Name) | Complete Local Name | "L5_NODE"  |
|12 | 11 bytes| `0xFF` (Manufacturer) | Length of the manufacturer segment | `0x0B` |
| 14-15 | 2 bytes | N/A |Company ID (Silicon Labs) | `0x47` `0x00` (Little-endian) |
| 16-19 | 4 bytes | N/A | Ambient Light Measurement | IEEE-754 Float (Lux)  |  
| 20-23 | 4 bytes | N/A | Wide Band Measurement | IEEE-754 Float (µW/cm²)  |  

## 📜 Licenses and Attributions
* **Application Code:** Copyright 2024 Silicon Laboratories Inc. Released under the Zlib License.  
* **Sensor Driver ([`light5.c` / `light5.h`](https://github.com/MikroElektronika/mikrosdk_click_v2/tree/2daa9277e10bc2b58bcd289406f8160047941076/clicks/light5)):** Copyright (C) 2026 MikroElektronika d.o.o. Released under this [License](https://github.com/MikroElektronika/mikrosdk_click_v2/blob/2daa9277e10bc2b58bcd289406f8160047941076/LICENSE.md). 
* The repository as a whole is distributed under the MIT License  
