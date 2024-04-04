/**
 * Copyright (c) 2015 - 2017, Nordic Semiconductor ASA
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form, except as embedded into a Nordic
 *    Semiconductor ASA integrated circuit in a product or a software update for
 *    such product, must reproduce the above copyright notice, this list of
 *    conditions and the following disclaimer in the documentation and/or other
 *    materials provided with the distribution.
 *
 * 3. Neither the name of Nordic Semiconductor ASA nor the names of its
 *    contributors may be used to endorse or promote products derived from this
 *    software without specific prior written permission.
 *
 * 4. This software, with or without modification, must only be used with a
 *    Nordic Semiconductor ASA integrated circuit.
 *
 * 5. Any software provided in binary form under this license must not be reverse
 *    engineered, decompiled, modified and/or disassembled.
 *
 * THIS SOFTWARE IS PROVIDED BY NORDIC SEMICONDUCTOR ASA "AS IS" AND ANY EXPRESS
 * OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY, NONINFRINGEMENT, AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL NORDIC SEMICONDUCTOR ASA OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
 * GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

 /** @file
  *
  * @defgroup ble_css Curb Strike Service Server
  * @{
  * @ingroup ble_sdk_srv
  *
  * @brief Curb Strike Service Server module.
  *
  * @details This module implements a custom Curb Strike Service with 2 sensor reading and past events Characteristics.
  *          During initialization, the module adds the Curb Strike Service and Characteristics
  *          to the BLE stack database.
  *
  *          The application must supply an event handler for receiving LED Button Service
  *          events. Using this handler, the service notifies the application when the
  *          LED value changes.
  *
  *          The service also provides a function for letting the application notify
  *          the state of the Button Characteristic to connected peers.
  *
  * @note The application must propagate BLE stack events to the LED Button Service
  *       module by calling ble_lbs_on_ble_evt() from the @ref softdevice_handler callback.
 */

#ifndef BLE_LBS_H__
#define BLE_LBS_H__

#include <stdint.h>
#include <stdbool.h>
#include "ble.h"
#include "ble_srv_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CSS_UUID_BASE        {{ 0xF5, 0xF6, 0xB4, 0x04, 0x36, 0x94, 0x9B, 0xA9, 0x3F, 0x45, 0x3B, 0x1E, 0x00, 0x00, 0xAD, 0x59 }}

#define CSS_UUID_SERVICE                    0x0001
#define CSS_UUID_SENSOR_ID                  0x0002
#define CSS_UUID_SENSOR_LAST_STRIKE_TIME    0x0003
#define CSS_UUID_SENSOR_LIVE_READING        0x0004

    // Forward declaration of the ble_lbs_t type.
    typedef struct ble_css_s ble_css_t;

    typedef void (*ble_css_sensor_last_strike_write_handler_t) (ble_css_t* p_css, uint8_t new_time);

    /** @brief Curb Strike Service init structure. This structure contains all options and data needed for
     *        initialization of the service.*/
    typedef struct
    {
        ble_css_sensor_last_strike_write_handler_t sensor_last_strike_write_handler; /**< Event handler to be called when the LED Characteristic is written. */
        char * sensor_id;
        uint8_t sensor_id_len;
        uint8_t * sensor_reading_ptr;
    } ble_css_init_t;

    /**@brief LED Button Service structure. This structure contains various status information for the service. */
    struct ble_css_s
    {
        uint16_t                    service_handle;                         /**< Handle of LED Button Service (as provided by the BLE stack). */
        ble_gatts_char_handles_t    sensor_id_char_handles;                 /**< Handles related to the Button Characteristic. */
        ble_gatts_char_handles_t    sensor_last_strike_time_char_handles;   /**< Handles related to the LED Characteristic. */
        ble_gatts_char_handles_t    sensor_live_reading_char_handles;       /**< Handles related to the Button Characteristic. */
        uint8_t                     uuid_type;                              /**< UUID type for the LED Button Service. */
        uint16_t                    conn_handle;                            /**< Handle of the current connection (as provided by the BLE stack). BLE_CONN_HANDLE_INVALID if not in a connection. */
        ble_css_sensor_last_strike_write_handler_t sensor_last_strike_write_handler;   /**< Event handler to be called when the LED Characteristic is written. */
    };

    /**@brief Function for initializing the LED Button Service.
     *
     * @param[out] p_lbs      LED Button Service structure. This structure must be supplied by
     *                        the application. It is initialized by this function and will later
     *                        be used to identify this particular service instance.
     * @param[in] p_lbs_init  Information needed to initialize the service.
     *
     * @retval NRF_SUCCESS If the service was initialized successfully. Otherwise, an error code is returned.
     */
    uint32_t ble_css_init(ble_css_t* p_css, const ble_css_init_t* p_css_init);

    /**@brief Function for handling the application's BLE stack events.
     *
     * @details This function handles all events from the BLE stack that are of interest to the LED Button Service.
     *
     * @param[in] p_lbs      LED Button Service structure.
     * @param[in] p_ble_evt  Event received from the BLE stack.
     */
    void ble_css_on_ble_evt(ble_css_t* p_css, ble_evt_t* p_css_evt);

    /**@brief Function for sending a button state notification.
     *
     * @param[in] p_lbs      LED Button Service structure.
     * @param[in] button_state  New button state.
     *
     * @retval NRF_SUCCESS If the notification was sent successfully. Otherwise, an error code is returned.
     */
    uint32_t ble_css_on_sensor_change(ble_css_t* p_css, uint8_t sensor_state);

    /**@brief Function for sending a button state notification.
     *
     * @param[in] p_lbs      LED Button Service structure.
     * @param[in] button_state  New button state.
     *
     * @retval NRF_SUCCESS If the notification was sent successfully. Otherwise, an error code is returned.
     */
    uint32_t ble_css_on_last_strike_time_change(ble_css_t* p_css, uint8_t sensor_state);

#ifdef __cplusplus
}
#endif

#endif // BLE_CSS_H__

/** @} */
