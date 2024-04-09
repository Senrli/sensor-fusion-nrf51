/**
 * Copyright (c) 2013 - 2017, Nordic Semiconductor ASA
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
#include "sdk_common.h"
#if NRF_MODULE_ENABLED(BLE_CSS)

/* Logging module definition */
#define NRF_LOG_MODULE_NAME "CSS"

/* Set both debug and log color as Green */
#define NRF_LOG_DEBUG_COLOR 3
#define NRF_LOG_INFO_COLOR 3


#include "ble_css.h"
#include "ble_srv_common.h"
#include "nrf_log.h"

#define SENSOR_ID_CHAR_NAME "SensorID"
#define SENSOR_LAST_STRIKE_TIME_CHAR_NAME "LastStrikeTime"
#define SENSOR_LIVE_READING_CHAR_NAME "LiveReading"


/**@brief Function for handling the Connect event.
 *
 * @param[in] p_lbs      LED Button Service structure.
 * @param[in] p_ble_evt  Event received from the BLE stack.
 */
static void on_connect(ble_css_t * p_css, ble_evt_t * p_ble_evt)
{
    p_css->conn_handle = p_ble_evt->evt.gap_evt.conn_handle;
}


/**@brief Function for handling the Disconnect event.
 *
 * @param[in] p_lbs      LED Button Service structure.
 * @param[in] p_ble_evt  Event received from the BLE stack.
 */
static void on_disconnect(ble_css_t * p_css, ble_evt_t * p_ble_evt)
{
    UNUSED_PARAMETER(p_ble_evt);
    p_css->conn_handle = BLE_CONN_HANDLE_INVALID;
}


/**@brief Function for handling the Write event.
 *
 * @param[in] p_lbs      LED Button Service structure.
 * @param[in] p_ble_evt  Event received from the BLE stack.
 */
static void on_write(ble_css_t * p_css, ble_evt_t * p_ble_evt)
{
    ble_gatts_evt_write_t * p_evt_write = &p_ble_evt->evt.gatts_evt.params.write;


    // Check and handle specific events for write different data
    // If it writes to the last strike time write characteristic
    // Then invoke the last strike write handler
    if ((p_evt_write->handle == p_css->sensor_last_strike_time_char_handles.value_handle) &&
        (p_evt_write->len == 1) &&
        (p_css->sensor_last_strike_write_handler != NULL))
    {
        p_css->sensor_last_strike_write_handler(p_css, p_evt_write->data[0]);
    }
}


void ble_css_on_ble_evt(ble_css_t * p_css, ble_evt_t * p_ble_evt)
{
    switch (p_ble_evt->header.evt_id)
    {
        case BLE_GAP_EVT_CONNECTED:
            on_connect(p_css, p_ble_evt);
            break;

        case BLE_GAP_EVT_DISCONNECTED:
            on_disconnect(p_css, p_ble_evt);
            break;

        case BLE_GAP_EVT_CONN_PARAM_UPDATE:
            NRF_LOG_DEBUG("GAP_EVT_CONN_PARAM_UPDATE\r\n");
            break;

        case BLE_GATTS_EVT_WRITE:
            on_write(p_css, p_ble_evt);
            break;

        default:
            // No implementation needed.
            break;
    }
}

/**@brief Function for adding the Sensor ID Characteristic.
 *
 * @param[in] p_css      Curb Strike Service structure.
 * @param[in] p_lbs_init Curb Strike Service initialization structure.
 *
 * @retval NRF_SUCCESS on success, else an error value from the SoftDevice
 */
static uint32_t sensor_id_char_add(ble_css_t * p_css, const ble_css_init_t * p_css_init)
{
    ble_gatts_char_md_t char_md;
    ble_gatts_attr_t    attr_char_value;
    ble_uuid_t          ble_uuid;
    ble_gatts_attr_md_t attr_md;

    memset(&char_md, 0, sizeof(char_md));

    char_md.p_char_user_desc = (uint8_t *)SENSOR_ID_CHAR_NAME;
    char_md.char_user_desc_size = strlen(SENSOR_ID_CHAR_NAME);
    char_md.char_user_desc_max_size = strlen(SENSOR_ID_CHAR_NAME);

    char_md.char_props.read   = 1;
    char_md.char_props.write  = 0;
    char_md.p_char_pf         = NULL;
    char_md.p_user_desc_md    = NULL;
    char_md.p_cccd_md         = NULL;
    char_md.p_sccd_md         = NULL;

    ble_uuid.type = p_css->uuid_type;
    ble_uuid.uuid = CSS_UUID_SENSOR_ID;

    memset(&attr_md, 0, sizeof(attr_md));

    /* Only enable read permission */
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&attr_md.read_perm);
    /* Disable write permission */
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&attr_md.write_perm);

    attr_md.vloc       = BLE_GATTS_VLOC_STACK;
    attr_md.rd_auth    = 0;
    attr_md.wr_auth    = 0;
    attr_md.vlen       = 0;

    memset(&attr_char_value, 0, sizeof(attr_char_value));

    attr_char_value.p_uuid       = &ble_uuid;
    attr_char_value.p_attr_md    = &attr_md;
    attr_char_value.init_len     = p_css_init->sensor_id_len;
    attr_char_value.init_offs    = 0;
    attr_char_value.max_len      = p_css_init->sensor_id_len;
    attr_char_value.p_value      = (uint8_t *) p_css_init->sensor_id;

    return sd_ble_gatts_characteristic_add(p_css->service_handle,
                                           &char_md,
                                           &attr_char_value,
                                           &p_css->sensor_id_char_handles);
}

/**@brief Function for adding the Sensor Last Strike Time Characteristic.
 *
 * @param[in] p_css      Curb Strike Service structure.
 * @param[in] p_css_init Curb Strike Service initialization structure.
 *
 * @retval NRF_SUCCESS on success, else an error value from the SoftDevice
 */
static uint32_t sensor_last_strike_time_char_add(ble_css_t * p_css, const ble_css_init_t * p_css_init)
{
    ble_gatts_char_md_t char_md;
    ble_gatts_attr_t    attr_char_value;
    ble_uuid_t          ble_uuid;
    ble_gatts_attr_md_t attr_md;

    memset(&char_md, 0, sizeof(char_md));

    char_md.p_char_user_desc = (uint8_t *)SENSOR_LAST_STRIKE_TIME_CHAR_NAME;
    char_md.char_user_desc_size = strlen(SENSOR_LAST_STRIKE_TIME_CHAR_NAME);
    char_md.char_user_desc_max_size = strlen(SENSOR_LAST_STRIKE_TIME_CHAR_NAME);

    char_md.char_props.read   = 1;
    char_md.char_props.write  = 1;
    char_md.char_props.notify = 1;
    // char_md.p_char_user_desc  = NULL;
    char_md.p_char_pf         = NULL;
    char_md.p_user_desc_md    = NULL;
    char_md.p_cccd_md         = NULL;
    char_md.p_sccd_md         = NULL;

    ble_uuid.type = p_css->uuid_type;
    ble_uuid.uuid = CSS_UUID_SENSOR_LAST_STRIKE_TIME;

    memset(&attr_md, 0, sizeof(attr_md));

    /* Enable read permission */
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&attr_md.read_perm);
    /* Enable write permission */
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&attr_md.write_perm);

    attr_md.vloc       = BLE_GATTS_VLOC_STACK;
    attr_md.rd_auth    = 0;
    attr_md.wr_auth    = 0;
    attr_md.vlen       = 0;

    memset(&attr_char_value, 0, sizeof(attr_char_value));

    attr_char_value.p_uuid       = &ble_uuid;
    attr_char_value.p_attr_md    = &attr_md;
    attr_char_value.init_len     = sizeof(uint8_t);
    attr_char_value.init_offs    = 0;
    attr_char_value.max_len      = sizeof(uint8_t);
    attr_char_value.p_value      = NULL;

    return sd_ble_gatts_characteristic_add(p_css->service_handle,
                                           &char_md,
                                           &attr_char_value,
                                           &p_css->sensor_last_strike_time_char_handles);
}

/**@brief Function for adding the Sensor Live Reading Characteristic.
 *
 * @param[in] p_css      Curb Strike Service structure.
 * @param[in] p_css_init Curb Strike Service initialization structure.
 *
 * @retval NRF_SUCCESS on success, else an error value from the SoftDevice
 */
static uint32_t sensor_live_reading_char_add(ble_css_t * p_css, const ble_css_init_t * p_css_init)
{
    ble_gatts_char_md_t char_md;
    ble_gatts_attr_t    attr_char_value;
    ble_uuid_t          ble_uuid;
    ble_gatts_attr_md_t attr_md;

    memset(&char_md, 0, sizeof(char_md));

    char_md.p_char_user_desc = (uint8_t *)SENSOR_LIVE_READING_CHAR_NAME;
    char_md.char_user_desc_size = strlen(SENSOR_LIVE_READING_CHAR_NAME);
    char_md.char_user_desc_max_size = strlen(SENSOR_LIVE_READING_CHAR_NAME);

    char_md.char_props.read   = 1;
    char_md.char_props.write  = 0;
    char_md.char_props.notify = 1;
    // char_md.p_char_user_desc  = NULL;
    char_md.p_char_pf         = NULL;
    char_md.p_user_desc_md    = NULL;
    char_md.p_cccd_md         = NULL;
    char_md.p_sccd_md         = NULL;

    ble_uuid.type = p_css->uuid_type;
    ble_uuid.uuid = CSS_UUID_SENSOR_LIVE_READING;

    memset(&attr_md, 0, sizeof(attr_md));

    /* Only enable read permission */
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&attr_md.read_perm);
    /* Disable write permission */
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&attr_md.write_perm);
    
    attr_md.vloc       = BLE_GATTS_VLOC_STACK;
    attr_md.rd_auth    = 0;
    attr_md.wr_auth    = 0;
    attr_md.vlen       = 0;

    memset(&attr_char_value, 0, sizeof(attr_char_value));

    attr_char_value.p_uuid       = &ble_uuid;
    attr_char_value.p_attr_md    = &attr_md;
    attr_char_value.init_len     = sizeof(uint8_t);
    attr_char_value.init_offs    = 0;
    attr_char_value.max_len      = sizeof(uint8_t);
    attr_char_value.p_value      = p_css_init->sensor_reading_ptr;

    return sd_ble_gatts_characteristic_add(p_css->service_handle,
                                           &char_md,
                                           &attr_char_value,
                                           &p_css->sensor_live_reading_char_handles);
}

uint32_t ble_css_init(ble_css_t * p_css, const ble_css_init_t * p_css_init)
{
    uint32_t   err_code;
    ble_uuid_t ble_uuid;

    // Initialize service structure.
    p_css->conn_handle       = BLE_CONN_HANDLE_INVALID;
    p_css->sensor_last_strike_write_handler = p_css_init->sensor_last_strike_write_handler;

    // Add a custom base UUID.
    ble_uuid128_t base_uuid = CSS_UUID_BASE;
    err_code = sd_ble_uuid_vs_add(&base_uuid, &p_css->uuid_type);
    VERIFY_SUCCESS(err_code);

    ble_uuid.type = p_css->uuid_type;
    ble_uuid.uuid = CSS_UUID_SERVICE;

    // Add the service
    err_code = sd_ble_gatts_service_add(BLE_GATTS_SRVC_TYPE_PRIMARY, &ble_uuid, &p_css->service_handle);
    VERIFY_SUCCESS(err_code);

    // Add sensor id characteristics
    err_code = sensor_id_char_add(p_css, p_css_init);
    VERIFY_SUCCESS(err_code);

    // Add last strike time characteristic
    err_code = sensor_last_strike_time_char_add(p_css, p_css_init);
    VERIFY_SUCCESS(err_code);

    // Add sensor lie reading characteristic
    err_code = sensor_live_reading_char_add(p_css, p_css_init);
    VERIFY_SUCCESS(err_code);

    return NRF_SUCCESS;
}

uint32_t ble_css_on_sensor_change(ble_css_t* p_css, uint8_t sensor_state) 
{
    uint32_t err_code;

    ble_gatts_value_t gatts_value;
    // Initialize value struct.
    memset(&gatts_value, 0, sizeof(gatts_value));

    gatts_value.len     = sizeof(uint8_t);
    gatts_value.offset  = 0;
    gatts_value.p_value = &sensor_state;

    err_code = sd_ble_gatts_value_set(p_css->conn_handle, 
                                p_css->sensor_live_reading_char_handles.value_handle,
                                &gatts_value);
    
    if (err_code != NRF_SUCCESS) {
        return err_code;
    }

    if (sensor_state && (p_css->conn_handle != BLE_CONN_HANDLE_INVALID)) {
        ble_gatts_hvx_params_t params;
        uint16_t len = sizeof(sensor_state);

        memset(&params, 0, sizeof(params));
        params.type = BLE_GATT_HVX_NOTIFICATION;
        params.handle = p_css->sensor_live_reading_char_handles.value_handle;
        params.p_data = &sensor_state;
        params.p_len = &len;

        err_code = sd_ble_gatts_hvx(p_css->conn_handle, &params);
    } 
    return err_code;
}

uint32_t ble_css_on_last_strike_time_change(ble_css_t* p_css, uint8_t timestamp)
{
    // TODO: Correct this into the current time
    ble_gatts_hvx_params_t params;
    uint16_t len = sizeof(timestamp);

    memset(&params, 0, sizeof(params));
    params.type = BLE_GATT_HVX_NOTIFICATION;
    params.handle = p_css->sensor_last_strike_time_char_handles.value_handle;
    params.p_data = &timestamp;
    params.p_len = &len;

    return sd_ble_gatts_hvx(p_css->conn_handle, &params);
}

#endif // NRF_MODULE_ENABLED(BLE_CSS)
