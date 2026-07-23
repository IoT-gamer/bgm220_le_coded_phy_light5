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
* **Optional:** Use Serial Monitor vscode entension to view status and light values.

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
2. Replace the default `app.c` with the `app.c` provided in this repository.
3. Add the `light5.c` and `light5.h` files from this repository.
4. Ensure your `.slcp` project file includes the following software components:
    * **Bluetooth > LE Controller > Features with Commands and Events > Extended Advertising**
    * **Platform > Driver > I2C > I2CSPM > mikrobus > I2C1 > SCL: PD02, SDA: PD03**
    * **Platform > Driver > UART > ARTDRV USART**
    * **Services > IO Stream > IO Stream***
    * **Services > IO Stream > IO Stream: Retarget STDIO**
    * **Services > IO Stream > IO Stream: STDLIB Configuration**

    note: you can uninstall **Legacy Advertiser** to save flash memory

5. Edit `cmake_gcc/CMakeLists.txt`:
    ```cmake
        add_executable(bgm220_le_coded_phy_light5
            ../light5.c
        )
        target_link_options(bgm220_le_coded_phy_light5 PUBLIC
            "-u_printf_float"
        )
    ```

6. Build the project and flash the binary to the BGM220.
7. **Optional:** Use Serial Monitor vscode entension to view status and light values.
6. Disconnect USB and power the BGM22O with **regulated** 3.3V supply connected to VMCU and GND pins.
7. **Optional:** Confirm broadcasting with NRF Connect on Android phone that supports Coded PHY.


## 📡 Custom Advertising Payload
The device broadcasts a custom 24-byte advertising payload containing the local name and manufacturer-specific data (Lux and Wide Band measurements).


| Byte Index            | Size           | Description   | Value |
|-----------------------|---------------|------------|-------|
| **0-2**      | **3 bytes**  | **Flags AD Structure**  | |
| 0	| 1 byte	| Length of Flags segment |	`0x02` |
| 1	| 1 byte |	AD Type: Flags	| `0x01` |
| 2	| 1 byte	| Flags Data (Gen. Discoverable) |	`0x06` |
| **3–11**	| **9 bytes**	| **Local Name AD Structure** | |
| 3	| 1 byte	| Length of Local Name segment	| `0x08` |
| 4	| 1 byte	| AD Type: Complete Local Name	| `0x09` |
| 5–11 | 7 bytes | Local Name String | `"L5_NODE"` |
| **12–23** |	**12 bytes**	| **Manufacturer Specific Data** | |
| 12 | 1 byte | Length of Manufacturer segment | `0x0B` (11 bytes following) |
| 13 |	1 byte	| AD Type: Manufacturer Specific |	`0xFF` | 
| 14–15 | 2 bytes | Company ID (Silicon Labs) | `0x47`, `0x00` (Little-endian)  |
| 16-19 | 4 bytes | Ambient Light Measurement (Lux) | IEEE-754 Float |  
| 20-23 | 4 bytes | Wide Band Measurement (µW/cm²) | IEEE-754 Float  |  

## 📜 Licenses and Attributions
* **Simplicity Studio 6 code:** Copyright 2025 Silicon Laboratories Inc. Released under the Zlib License.  
* **Sensor Driver ([`light5.c` / `light5.h`](https://github.com/MikroElektronika/mikrosdk_click_v2/tree/2daa9277e10bc2b58bcd289406f8160047941076/clicks/light5)):** Copyright (C) 2026 MikroElektronika d.o.o. Released under this [License](https://github.com/MikroElektronika/mikrosdk_click_v2/blob/2daa9277e10bc2b58bcd289406f8160047941076/LICENSE.md). 
* The repository as a whole is distributed under the MIT License  
