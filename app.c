/***************************************************************************//**
 * @file
 * @brief Core application logic.
 *******************************************************************************
 * # License
 * <b>Copyright 2024 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************/
#include "sl_bt_api.h"
#include "sl_main_init.h"
#include "app_assert.h"
#include "app.h"
#include "em_gpio.h"
#include "sl_i2cspm_instances.h"
#include "light5.h"
#include "sl_sleeptimer.h"
// #include "app_log.h"
#include <stdio.h> 
#include <string.h> 

// The advertising set handle allocated from Bluetooth stack.
static uint8_t advertising_set_handle = 0xff;

// Light 5 Click instance
static light5_t light5;

// Sleeptimer handle for sensor readings
static sl_sleeptimer_timer_handle_t sensor_timer;

// Construct our Custom Advertising Payload
// Total Length: 24 bytes
static uint8_t adv_data[24] = {
    // 1. Flags AD type (Length 2, Type 0x01, Data 0x06 - Gen. Discoverable, no BR/EDR)
    0x02, 0x01, 0x06,
    
    // 2. Complete Local Name AD type (Length 8, Type 0x09, Data "L5_NODE")
    0x08, 0x09, 'L', '5', '_', 'N', 'O', 'D', 'E',
    
    // 3. Manufacturer Specific Data AD type
    0x0B, // Length of this segment (1 byte type + 2 byte Company ID + 4 byte lux + 4 byte wideband)
    0xFF, // AD type (0xFF = Manufacturer Specific)
    0x47, 0x00, // Company ID (0x0047 = Silicon Labs, little-endian)
    
    // Placeholder for float values (Little-endian layout)
    0x00, 0x00, 0x00, 0x00, // Byte index 16-19: Lux
    0x00, 0x00, 0x00, 0x00  // Byte index 20-23: Wide Band
};

// Timer callback runs in interrupt context. 
// We use external signals to safely defer execution to the main BLE event loop.
static void sensor_timer_callback(sl_sleeptimer_timer_handle_t *handle, void *data)
{
    (void)handle;
    (void)data;
    // Send external signal '1' to the Bluetooth stack
    sl_bt_external_signal(1); 
}

// Application Init.
void app_init(void)
{
    printf("Application Init - LE Coded PHY Broadcaster\r\n");
    // app_log_info("Application Init - LE Coded PHY Broadcaster" APP_LOG_NL);

    light5.slave_address = LIGHT5_DEVICE_ADDRESS_1; 
    
    if (LIGHT5_ERROR == light5_check_communication(&light5)) {
        printf("Communication error! Check I2C wiring.\r\n");
        // app_log_error("Communication error! Check I2C wiring." APP_LOG_NL);
    } else {
        printf("Light 5 Sensor found.\r\n");
        // app_log_info("Light 5 Sensor found." APP_LOG_NL);
        light5_default_cfg(&light5);
    }
}

// Application Process Action.
void app_process_action(void)
{
    // Empty. Sensor reading handled by sleep timer and external signal.
}

/**************************************************************************//**
 * Bluetooth stack event handler.
 * This overrides the default weak implementation.
 *
 * @param[in] evt Event coming from the Bluetooth stack.
 *****************************************************************************/
void sl_bt_on_event(sl_bt_msg_t *evt)
{
  sl_status_t sc;

  switch (SL_BT_MSG_ID(evt->header)) {
    case sl_bt_evt_system_boot_id:
      // Create an advertising set.
      sc = sl_bt_advertiser_create_set(&advertising_set_handle);
      app_assert_status(sc);

      // Set advertising PHY to LE Coded (125k) using the Extended Advertiser API
      sc = sl_bt_extended_advertiser_set_phy(advertising_set_handle, 
                                             sl_bt_gap_phy_coded, 
                                             sl_bt_gap_phy_coded);
      app_assert_status(sc);

      // Set advertising interval to 100ms.
      sc = sl_bt_advertiser_set_timing(
        advertising_set_handle,
        160, 
        160, 
        0,   
        0);  
      app_assert_status(sc);

      // Set the initial custom payload data (Updated 3-argument signature)
      sc = sl_bt_extended_advertiser_set_data(advertising_set_handle,
                                              sizeof(adv_data),
                                              adv_data);
      app_assert_status(sc);

      // Start Extended Advertising (Non-Connectable)
      sc = sl_bt_extended_advertiser_start(advertising_set_handle,
                                           sl_bt_extended_advertiser_non_connectable,
                                           0);
      app_assert_status(sc);

      printf("Started LE Coded PHY Broadcasting...\r\n");
      // app_log_info("Started LE Coded PHY Broadcasting..." APP_LOG_NL);

      // Start the periodic sleep timer to trigger every 1000 ms
      sc = sl_sleeptimer_start_periodic_timer_ms(&sensor_timer,
                                                 1000,
                                                 sensor_timer_callback,
                                                 NULL,
                                                 0,
                                                 0);
      app_assert_status(sc);
      break;

    // -------------------------------
    // Catch the external signal sent by the timer interrupt
    case sl_bt_evt_system_external_signal_id:
      if (evt->data.evt_system_external_signal.extsignals & 1) {
          light5_data_t light_data;
          
          if (LIGHT5_OK == light5_read_data(&light5, &light_data)) {
              printf("Broadcasting - Light: %.1f lux | Wide Band: %.1f uW/cm2\r\n", 
                     light_data.lux, light_data.wide_band);
              // char log_buffer[64];
              // sprintf(log_buffer, "Broadcasting - Light: %.1f lux | Wide Band: %.1f uW/cm2\r\n", light_data.lux, light_data.wide_band);
              // app_log_debug("%s", log_buffer);

              // Inject the IEEE-754 float bytes
              memcpy(&adv_data[16], &light_data.lux, sizeof(float));
              memcpy(&adv_data[20], &light_data.wide_band, sizeof(float));

              // Update the active extended advertisement data (Updated 3-argument signature)
              sl_bt_extended_advertiser_set_data(advertising_set_handle,
                                                 sizeof(adv_data),
                                                 adv_data);
          } else {
              printf("Error reading sensor data.\r\n");
              // app_log_error("Error reading sensor data." APP_LOG_NL);
          }
      }
      break;

    case sl_bt_evt_connection_opened_id:
    case sl_bt_evt_connection_closed_id:
      break;

    default:
      break;
  }
}
