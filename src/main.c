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

 /**
  * @brief Blinky Sample Application main file.
  *
  * This file contains the source code for a sample server application using the LED Button service.
  */

#include <stdint.h>
#include <string.h>
#include "nordic_common.h"
#include "nrf.h"
#include "app_error.h"
#include "ble.h"
#include "ble_hci.h"
#include "ble_srv_common.h"
#include "ble_conn_params.h"
#include "softdevice_handler.h"
#include "app_timer.h"
#include "app_button.h"
#include "nrf_drv_clock.h"

#include "bsp.h"
#include "ble_gap.h"

/* GPIO task events */
#include "nrf_drv_gpiote.h"

/* Logging commands */
#define NRF_LOG_MODULE_NAME "MAIN"
#define NRF_LOG_DEBUG_COLOR 6
#define NRF_LOG_INFO_COLOR 6

#include "nrf_log.h"
#include "nrf_log_ctrl.h"

/* Included from twi_scanner */
#include "app_util_platform.h"

/* For IO imports */ 
#include "io.h"

/* For UART Imports */
#include "app_uart.h"

/* For SSD1306 */
#include "app_twi.h"
#include "ssd1306.h"

/*  HX710 driver */
#include "hx710.h"

/* BLE Advertising Services*/
#include "ble_advdata.h"
#include "ble_advertising.h"

/* BLE services */
#include "ble_css.h"
#include "ble_dis.h"
#include "ble_cts_c.h"

/* Utilities */
#include "moving_avg.h"
#include "timestamp.h"
#include "nrf_delay.h"
#include "sensor.h"

#define APP_TIMER_PRESCALER             0                                           /**< Value of the RTC1 PRESCALER register. */
#define APP_TIMER_MAX_TIMERS            6                                           /**< Maximum number of simultaneously created timers. */
#define APP_TIMER_OP_QUEUE_SIZE         4                                           /**< Size of timer operation queues. */
#define APP_TIMER_CLOCK_FREQ            32768                                       /**< Clock speed of timer signal. */


#define CENTRAL_LINK_COUNT              0                                           /**< Number of central links used by the application. When changing this number remember to adjust the RAM settings*/
#define PERIPHERAL_LINK_COUNT           1                                           /**< Number of peripheral links used by the application. When changing this number remember to adjust the RAM settings*/

#if (NRF_SD_BLE_API_VERSION == 3)
#define NRF_BLE_MAX_MTU_SIZE            GATT_MTU_SIZE_DEFAULT                       /**< MTU size used in the softdevice enabling and to reply to a BLE_GATTS_EVT_EXCHANGE_MTU_REQUEST event. */
#endif

#define APP_FEATURE_NOT_SUPPORTED       BLE_GATT_STATUS_ATTERR_APP_BEGIN + 2        /**< Reply when unsupported features are requested. */

#define ADVERTISING_LED_PIN             BSP_BOARD_LED_0                             /**< Is on when device is advertising. */
#define CONNECTED_LED_PIN               BSP_BOARD_LED_1                             /**< Is on when device has connected. */

#define POWER_LED_PIN                   BSP_BOARD_LED_0                             /**< Is on when device is advertising. */
#define STRIKE_LED_PIN                  BSP_BOARD_LED_1                             /**< Is on when device has connected. */

#define LEDBUTTON_LED_PIN               BSP_BOARD_LED_2                             /**< LED to be toggled with the help of the LED Button Service. */
#define LEDBUTTON_BUTTON_PIN            BSP_BUTTON_0                                /**< Button that will trigger the notification event with the LED Button Service */

#define DEVICE_NAME                     "Curb Strike Comms"                         /**< Name of device. Will be included in the advertising data. */
#define MANUFACTURER_NAME               "SUTDCapstoneS48-2023"                       /**< Manufacturer. Will be passed to Device Information Service. */
#define MODEL_NUM                       "COMMSV0.1"                            /**< Model number. Will be passed to Device Information Service. */
#define MANUFACTURER_ID                 0x1122334455                                /**< Manufacturer ID, part of System ID. Will be passed to Device Information Service. */
#define ORG_UNIQUE_ID                   0x667788                                    /**< Organizational Unique ID, part of System ID. Will be passed to Device Information Service. */


#define APP_ADV_INTERVAL                64                                          /**< The advertising interval (in units of 0.625 ms; this value corresponds to 40 ms). */
#define APP_ADV_TIMEOUT_IN_SECONDS      BLE_GAP_ADV_TIMEOUT_GENERAL_UNLIMITED       /**< The advertising time-out (in units of seconds). When set to 0, we will never time out. */


#define MIN_CONN_INTERVAL               MSEC_TO_UNITS(100, UNIT_1_25_MS)            /**< Minimum acceptable connection interval (0.5 seconds). */
#define MAX_CONN_INTERVAL               MSEC_TO_UNITS(200, UNIT_1_25_MS)            /**< Maximum acceptable connection interval (1 second). */
#define SLAVE_LATENCY                   0                                           /**< Slave latency. */
#define CONN_SUP_TIMEOUT                MSEC_TO_UNITS(4000, UNIT_10_MS)             /**< Connection supervisory time-out (4 seconds). */
#define FIRST_CONN_PARAMS_UPDATE_DELAY  APP_TIMER_TICKS(20000, APP_TIMER_PRESCALER) /**< Time from initiating event (connect or start of notification) to first time sd_ble_gap_conn_param_update is called (15 seconds). */
#define NEXT_CONN_PARAMS_UPDATE_DELAY   APP_TIMER_TICKS(5000, APP_TIMER_PRESCALER)  /**< Time between each call to sd_ble_gap_conn_param_update after the first call (5 seconds). */
#define MAX_CONN_PARAMS_UPDATE_COUNT    3                                           /**< Number of attempts before giving up the connection parameter negotiation. */

#define APP_GPIOTE_MAX_USERS            2                                           /**< Maximum number of users of the GPIOTE handler. */
#define BUTTON_DETECTION_DELAY          APP_TIMER_TICKS(50, APP_TIMER_PRESCALER)    /**< Delay from a GPIOTE event until a button is reported as pushed (in number of timer ticks). */

#define DEAD_BEEF                       0xDEADBEEF                                  /**< Value used as error code on stack dump, can be used to identify stack location on stack unwind. */

#define SYS_TIMER_DELAY             APP_TIMER_TICKS(100000, APP_TIMER_PRESCALER)  /**< Delay after connection until security request is sent, if necessary (ticks). */
#define POWER_LED_TIMER_DELAY       APP_TIMER_TICKS(500, APP_TIMER_PRESCALER) 
#define STRIKE_LED_TIMER_DELAY      APP_TIMER_TICKS(1000, APP_TIMER_PRESCALER) 
#define SENSOR_INIT_TIMER_DELAY     APP_TIMER_TICKS(5000, APP_TIMER_PRESCALER) 


APP_TIMER_DEF(sys_timer);                                                       /* Global log timer instance */
APP_TIMER_DEF(power_led_timer);                                                 /* power led timer */
APP_TIMER_DEF(strike_led_timer);                                                /* curb strike led timer */    
APP_TIMER_DEF(sensor_init_timer);                                               /* sensor initialization timer */

static uint16_t                         m_conn_handle = BLE_CONN_HANDLE_INVALID;    /**< Handle of the current connection. */
static ble_css_t                        m_css;                                      /**< LED Button Service instance. */
static ble_uuid_t                       m_adv_uuids[] = {{CSS_UUID_SERVICE, BLE_UUID_TYPE_VENDOR_BEGIN},
                                                         {BLE_UUID_DEVICE_INFORMATION_SERVICE, BLE_UUID_TYPE_BLE}};  /**< Universally unique service identifier. */

/* Macro definitions for the Serial interface */
#define MAX_TEST_DATA_BYTES     (15U)                /**< max number of test bytes to be used for tx and rx. */
#define UART_TX_BUF_SIZE 256                         /**< UART TX buffer size. */
#define UART_RX_BUF_SIZE 256                         /**< UART RX buffer size. */

// /* Enable each sensor module as a set */
// #define SENSOR_1_EN         1
// #define SENSOR_2_EN         1
// #define SENSOR_3_EN         1
// #define SENSOR_GROUP_ELEM   2
// #define SENSOR_COUNT ((SENSOR_1_EN > 0) + (SENSOR_2_EN > 0) + (SENSOR_3_EN > 0)) * SENSOR_GROUP_ELEM



// #if SENSOR_1_EN > 0
// /* Sensor struct for the hx710 sensor set 1 */
// static hx710_t hx710_1_1;
// static hx710_t hx710_1_2;
// #endif

// #if SENSOR_2_EN > 0
// /* Sensor struct for the hx710 sensor set 2 */
// static hx710_t hx710_2_1;
// static hx710_t hx710_2_2;
// #endif

// #if SENSOR_3_EN > 0
// /* Sensor struct for the hx710 sensor set 3 */
// static hx710_t hx710_3_1;
// static hx710_t hx710_3_2;
// #endif

// /* Array of pointers to hx710_t structs */
// const hx710_t *sensor_pointers[SENSOR_COUNT] = {
// #if SENSOR_1_EN > 0
//     &hx710_1_1,
//     &hx710_1_2,
// #endif
// #if SENSOR_2_EN > 0
//     &hx710_2_1,
//     &hx710_2_2,
// #endif
// #if SENSOR_3_EN > 0
//     &hx710_3_1,
//     &hx710_3_2,
// #endif
// };

static volatile int is_init = 0; /* Flag to signify the initialization phase for sensors, no reading shall be registered as strike*/

 
static hx710_t hx710_1 = { HX710_1_CLK, HX710_1_DAT};        /* HX710 sensor 1*/

static moving_avg_t avg_arr_1;                             /* Initialisation of the moving average obj for curb strike */

static sensor_t sensor_1 = {&hx710_1, "sensor1", &avg_arr_1, 0, 0, 0, 0, 0};  /* Sensor 1 Struct */

static volatile int new_val_1 = 0; /* Flag to show the new value is available for sensor 1 */

static hx710_t hx710_2 = { HX710_2_CLK, HX710_2_DAT};        /* HX710 sensor 1*/

static moving_avg_t avg_arr_2;                             /* Initialisation of the moving average obj for curb strike */

static sensor_t sensor_2 = {&hx710_2, "sensor2", &avg_arr_2, 0, 0, 0, 0, 0};  /* Sensor 1 Struct */

static volatile int new_val_2 = 0; /* Flag to show the new value is available for sensor 1 */

/**@brief   Function for handling app_uart events.
 *
 * @details This function will receive a single character from the app_uart module and append it to
 *          a string. The string will be be sent over BLE when the last character received was a
 *          'new line' i.e '\r\n' (hex 0x0D) or if the string has reached a length of
 *          @ref NUS_MAX_DATA_LENGTH.
 */
/**@snippet [Handling the data received over UART] */
void uart_event_handle(app_uart_evt_t * p_event)
{
    static uint8_t data_array[MAX_TEST_DATA_BYTES];
    static uint8_t index = 0;
    uint32_t       err_code;

    switch (p_event->evt_type)
    {
        case APP_UART_DATA_READY:
            NRF_LOG_DEBUG("Serial New data\r\n");
            UNUSED_VARIABLE(app_uart_get(&data_array[index]));
            index++;

            UNUSED_VARIABLE(err_code);
            break;

        case APP_UART_COMMUNICATION_ERROR:
            NRF_LOG_ERROR("Serial COMM ERR\r\n");
            APP_ERROR_HANDLER(p_event->data.error_communication);
            break;

        case APP_UART_FIFO_ERROR:
            APP_ERROR_HANDLER(p_event->data.error_code);
            break;

        default:
            break;
    }
}
/**@snippet [Handling the data received over UART] */

/**
 * @brief Function for assert macro callback.
 *
 * @details This function will be called in case of an assert in the SoftDevice.
 *
 * @warning This handler is an example only and does not fit a final product. You need to analyze
 *          how your product is supposed to react in case of Assert.
 * @warning On assert from the SoftDevice, the system can only recover on reset.
 *
 * @param[in] line_num    Line number of the failing ASSERT call.
 * @param[in] p_file_name File name of the failing ASSERT call.
 */
void assert_nrf_callback(uint16_t line_num, const uint8_t* p_file_name)
{
    app_error_handler(DEAD_BEEF, line_num, p_file_name);
}


/**
 * @brief The fault handler for the faults that occur in runtime
 *
 * For debugging purposes, all errors will just be ignored for now
 * @param id
 * @param pc
 * @param info
 */
void app_error_fault_handler(uint32_t id, uint32_t pc, uint32_t info)
{
#ifdef DEBUG
    app_error_print(id, pc, info);
#endif

    NRF_LOG_ERROR("Fault %x at %x, %x \r\n", id, pc, info);
    NRF_LOG_FLUSH();
    bsp_board_leds_on();
}

/**@brief Function for handling the main timer time-out.
 *
 * @details This function will be called each time the main timer expires.
 *
 * @param[in] p_context  Pointer used for passing some arbitrary information (context) from the
 *                       app_start_timer() call to the time-out handler.
 */
static void sys_timer_timeout_handler(void * p_context)
{
    // uint32_t             err_code;

    // NRF_LOG_DEBUG("sys timer timeout!\r\n");
}

/**@brief Function for handling the power led time-out.
 *
 * @details This function will be called each time the power led timer expires.
 *
 * @param[in] p_context  Pointer used for passing some arbitrary information (context) from the
 *                       app_start_timer() call to the time-out handler.
 */
static void power_led_timer_timeout_handler(void * p_context)
{
    // uint32_t             err_code;

    // NRF_LOG_DEBUG("sys timer timeout!\r\n");
    bsp_board_led_invert(POWER_LED_PIN);

}

/**@brief Function for handling the curb strike led time-out.
 *
 * @details This function will be called each time the strike led timer expires.
 *
 * @param[in] p_context  Pointer used for passing some arbitrary information (context) from the
 *                       app_start_timer() call to the time-out handler.
 */
static void strike_led_timer_timeout_handler(void * p_context)
{
    // uint32_t             err_code;

    // NRF_LOG_DEBUG("sys timer timeout!\r\n");
    bsp_board_led_off(STRIKE_LED_PIN);
}

/**@brief Function for handling the sensor init time-out.
 *
 * @details This function will be called each time the strike led timer expires.
 *
 * @param[in] p_context  Pointer used for passing some arbitrary information (context) from the
 *                       app_start_timer() call to the time-out handler.
 */
static void sensor_init_timer_timeout_handler(void * p_context)
{
    // uint32_t             err_code;

    // NRF_LOG_DEBUG("sys timer timeout!\r\n");
    is_init = 0;
}

// TODO: uncomment this if needed to use i2c devices
// /**
//  * @brief TWI events handler.
//  */
// void twi_handler(nrf_drv_twi_evt_t const * p_event, void * p_context)
// {
//     switch (p_event->type)
//     {
//         case NRF_DRV_TWI_EVT_DONE:
//             break;
//         default:
//             break;
//     }
// }

// // TWI (with transaction manager) initialization.
// static void twi_config(void)
// {
//     uint32_t err_code;

//     nrf_drv_twi_config_t const config = {
//        .scl                = I2C0_SCK,
//        .sda                = I2C0_SDA,
//        .frequency          = NRF_TWI_FREQ_100K,
//        .interrupt_priority = APP_IRQ_PRIORITY_LOWEST,
//        .clear_bus_init     = false
//     };

//     err_code = nrf_drv_twi_init(&m_twi, &config, twi_handler, NULL);
//     APP_ERROR_CHECK(err_code);          //generic error check for all

//     nrf_drv_twi_enable(&m_twi);
// }


/**@brief Function for handling advertising events.
 *
 * @details This function will be called for advertising events which are passed to the application.
 *
 * @param[in] ble_adv_evt  Advertising event.
 */
static void on_adv_evt(ble_adv_evt_t ble_adv_evt)
{
    uint32_t err_code;
    NRF_LOG_DEBUG("on_adv_evt: %d\r\n", ble_adv_evt);
    switch (ble_adv_evt)
    {
    case BLE_ADV_EVT_FAST:
        err_code = bsp_indication_set(BSP_INDICATE_ADVERTISING);
        APP_ERROR_CHECK(err_code);
        break;
    case BLE_ADV_EVT_IDLE:
        // TODO: remove the comment after testing
        //sleep_mode_enter();
        break;
    default:
        break;
    }
}

/**@brief Function for the LEDs initialization.
 *
 * @details Initializes all LEDs used by the application.
 */
static void leds_init(void)
{
    uint32_t err_code;

    bsp_board_leds_init();
    bsp_board_led_on(POWER_LED_PIN);
    err_code = app_timer_start(power_led_timer, POWER_LED_TIMER_DELAY, NULL);
    APP_ERROR_CHECK(err_code);
}

/**@brief Function for the DAT pin low handler.
 *
 * @details called when the data pin is low
 */
void in_pin_handler(nrf_drv_gpiote_pin_t pin, nrf_gpiote_polarity_t action)
{   
    
    if(pin == HX710_1_DAT) {
        nrf_drv_gpiote_in_event_disable(HX710_1_DAT);
        new_val_1 = 1;
    } else if (pin == HX710_2_DAT) {
        nrf_drv_gpiote_in_event_disable(HX710_2_DAT);
        new_val_2 = 1;
    }

    // unsigned long avg, timestamp, time_ms;
    // long reading, grad_new, delta_p;

    // timestamp = getTicks32();
    // reading = hx710_read(&hx710_1);
    // if (reading >= 0){
    //     moving_avg_push(&avg_arr_1, reading);
    //     avg = moving_avg_calc(&avg_arr_1);
    //     time_ms = ((long)timestamp - (long)(&sensor_1)->last_read_timestamp) * 1000 / TIMER_TICKS_PER_SECOND;
    //     delta_p = ((long)avg - (long)(&sensor_1)->prev_avg);
    //     grad_new = delta_p / (long)time_ms;
        
    //     (&sensor_1)->prev_avg = avg;
    //     (&sensor_1)->last_read_timestamp = timestamp;


    //     if (is_init) {
    //         NRF_LOG_DEBUG("sensor init\r\n");
    //         nrf_drv_gpiote_in_event_enable(HX710_1_DAT, true);
    //         return;
    //     }

    //     if((grad_new >= GRAD && (&sensor_1)->new_latent_state) || (grad_new < GRAD && !(&sensor_1)->new_latent_state)) {
    //         if ((&sensor_1)->latent_state_cnt < TRIGGER_SAMPLES) {
    //             (&sensor_1)->latent_state_cnt++;
    //         }
            
    //         if ((&sensor_1)->latent_state_cnt == TRIGGER_SAMPLES) {
    //             if ((&sensor_1)->strike != (&sensor_1)->new_latent_state){                    
    //                 if((&sensor_1)->new_latent_state) {
    //                     NRF_LOG_INFO("STRIKE - time: %d, reading: %d, avg: %d, delta_p: %d, grad: %d\r\n", timestamp, reading, avg, delta_p, grad_new);
    //                     bsp_board_led_on(STRIKE_LED_PIN);
    //                     err_code = app_timer_start(strike_led_timer, STRIKE_LED_TIMER_DELAY, NULL);
    //                     APP_ERROR_CHECK(err_code);
    //                 }
                    
    //                 err_code = ble_css_on_sensor_change(&m_css, (&sensor_1)->new_latent_state);
    //                 if (err_code != NRF_SUCCESS &&
    //                     err_code != BLE_ERROR_INVALID_CONN_HANDLE &&
    //                     err_code != NRF_ERROR_INVALID_STATE)
    //                 {
    //                     APP_ERROR_CHECK(err_code);
    //                 }
    //                 (&sensor_1)->strike = (&sensor_1)->new_latent_state;
    //             }
    //         }
    //     } else {
    //         (&sensor_1)->new_latent_state = grad_new >= GRAD;
    //         (&sensor_1)->latent_state_cnt = 1;
    //     }
    // }

}

/**@brief Function for the GPIO initialization.
 *
 * @details Initializes GPIO used by the application.
 */
static void gpio_init(void)
{
    uint32_t err_code;

    err_code = nrf_drv_gpiote_init();
    APP_ERROR_CHECK(err_code);

    nrf_drv_gpiote_in_config_t in_config = GPIOTE_CONFIG_IN_SENSE_HITOLO(false);
    in_config.pull = NRF_GPIO_PIN_NOPULL;

    err_code = nrf_drv_gpiote_in_init(HX710_1_DAT, &in_config, in_pin_handler);
    APP_ERROR_CHECK(err_code);

    err_code = nrf_drv_gpiote_in_init(HX710_2_DAT, &in_config, in_pin_handler);
    APP_ERROR_CHECK(err_code);

}



/**@brief Function for the Timer initialization.
 *
 * @details Initializes the timer module.
 */
static void timers_init(void)
{
    uint32_t err_code;

    // Initialize timer module, making it use the scheduler
    APP_TIMER_INIT(APP_TIMER_PRESCALER, APP_TIMER_OP_QUEUE_SIZE, false);

    // NRF_LOG_DEBUG("timer: %ld\r\n", app_timer_cnt_get());

    // Create security request timer.
    err_code = app_timer_create(&sys_timer,
                                APP_TIMER_MODE_REPEATED,
                                sys_timer_timeout_handler);
    APP_ERROR_CHECK(err_code);

    err_code = app_timer_start(sys_timer, SYS_TIMER_DELAY, NULL);
    APP_ERROR_CHECK(err_code);

    // Create security request timer.
    err_code = app_timer_create(&power_led_timer,
                                APP_TIMER_MODE_REPEATED,
                                power_led_timer_timeout_handler);
    APP_ERROR_CHECK(err_code);

    // err_code = app_timer_start(power_led_timer, POWER_LED_TIMER_DELAY, NULL);
    // APP_ERROR_CHECK(err_code);

    // Create security request timer.
    err_code = app_timer_create(&strike_led_timer,
                                APP_TIMER_MODE_SINGLE_SHOT,
                                strike_led_timer_timeout_handler);
    APP_ERROR_CHECK(err_code);

    // err_code = app_timer_start(strike_led_timer, STRIKE_LED_TIMER_DELAY, NULL);
    // APP_ERROR_CHECK(err_code);

    // Create security request timer.
    err_code = app_timer_create(&sensor_init_timer,
                                APP_TIMER_MODE_SINGLE_SHOT,
                                sensor_init_timer_timeout_handler);
    APP_ERROR_CHECK(err_code);

    

}

/**@brief  Function for initializing the UART module.
 */
/**@snippet [UART Initialization] */
static void uart_init(void)
{   

    uint32_t                     err_code;
    const app_uart_comm_params_t comm_params =
    {
        USART0_RX_PIN_NUMBER,
        USART0_TX_PIN_NUMBER,
        USART0_RTS_PIN_NUMBER,
        USART0_CTS_PIN_NUMBER,
        USART0_HWFC,
        false,
        UART_BAUDRATE_BAUDRATE_Baud115200
    };

    // Put the tx pullup 
    // Change all the input pins to pullup
    // Changed the SDK
    // Refer to the link https://www.cnblogs.com/TorryLong/p/13631540.html
    // nrf_gpio_cfg_input(USART0_RX_PIN_NUMBER, NRF_GPIO_PIN_PULLUP);

    APP_UART_FIFO_INIT( &comm_params,
                       UART_RX_BUF_SIZE,
                       UART_TX_BUF_SIZE,
                       uart_event_handle,
                       APP_IRQ_PRIORITY_LOWEST,
                       err_code);

    APP_ERROR_CHECK(err_code);
}
/**@snippet [UART Initialization] */


/**@brief Function for the GAP initialization.
 *
 * @details This function sets up all the necessary GAP (Generic Access Profile) parameters of the
 *          device including the device name, appearance, and the preferred connection parameters.
 */
static void gap_params_init(void)
{
    uint32_t                err_code;
    ble_gap_conn_params_t   gap_conn_params;
    ble_gap_conn_sec_mode_t sec_mode;

    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&sec_mode);

    err_code = sd_ble_gap_device_name_set(&sec_mode,
        (const uint8_t*)DEVICE_NAME,
        strlen(DEVICE_NAME));
    APP_ERROR_CHECK(err_code);

    memset(&gap_conn_params, 0, sizeof(gap_conn_params));

    gap_conn_params.min_conn_interval = MIN_CONN_INTERVAL;
    gap_conn_params.max_conn_interval = MAX_CONN_INTERVAL;
    gap_conn_params.slave_latency = SLAVE_LATENCY;
    gap_conn_params.conn_sup_timeout = CONN_SUP_TIMEOUT;

    err_code = sd_ble_gap_ppcp_set(&gap_conn_params);
    APP_ERROR_CHECK(err_code);
}


/**@brief Function for initializing the Advertising functionality.
 */
static void advertising_init(void)
{
    uint32_t               err_code;
    ble_advdata_t          advdata;
    ble_advdata_t          scanrsp;
    ble_adv_modes_config_t options;

    // Build advertising data struct to pass into @ref ble_advertising_init.
    memset(&advdata, 0, sizeof(advdata));
    advdata.name_type = BLE_ADVDATA_FULL_NAME;
    advdata.include_appearance = false;
    advdata.flags = BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE;

    memset(&scanrsp, 0, sizeof(scanrsp));
    scanrsp.uuids_complete.uuid_cnt = sizeof(m_adv_uuids) / sizeof(m_adv_uuids[0]);
    scanrsp.uuids_complete.p_uuids = m_adv_uuids;

    memset(&options, 0, sizeof(options));
    options.ble_adv_fast_enabled = true;
    options.ble_adv_fast_interval = APP_ADV_INTERVAL;
    options.ble_adv_fast_timeout = APP_ADV_TIMEOUT_IN_SECONDS;

    err_code = ble_advertising_init(&advdata, &scanrsp, &options, on_adv_evt, NULL);
    APP_ERROR_CHECK(err_code);
}




/**@brief Function for handling write events to the sensor last strike characteristic.
 *
 * @param[in] p_lbs     Instance of Curb Strike Service to which the write applies.
 * @param[in] newtime   Written value to trigger the reset of time.
 */
static void sensor_last_strike_write_handler(ble_css_t* p_css, uint8_t newtime)
{
    NRF_LOG_INFO("Reset Last Strike Time!\r\n");
}


/**@brief Function for initializing services that will be used by the application.
 */
static void services_init(void)
{
    uint32_t       err_code;
    ble_css_init_t css_init;
    ble_dis_init_t   dis_init;
    ble_dis_sys_id_t sys_id;

    // Initialize Device Information Service.
    memset(&dis_init, 0, sizeof(dis_init));

    ble_srv_ascii_to_utf8(&dis_init.manufact_name_str, MANUFACTURER_NAME);
    ble_srv_ascii_to_utf8(&dis_init.model_num_str, MODEL_NUM);

    sys_id.manufacturer_id            = MANUFACTURER_ID;
    sys_id.organizationally_unique_id = ORG_UNIQUE_ID;
    dis_init.p_sys_id                 = &sys_id;

    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&dis_init.dis_attr_md.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&dis_init.dis_attr_md.write_perm);

    err_code = ble_dis_init(&dis_init);
    APP_ERROR_CHECK(err_code);

    // Intialize Curb Strike Service
    css_init.sensor_last_strike_write_handler = sensor_last_strike_write_handler;
    css_init.sensor_id = sensor_1.name;
    css_init.sensor_id_len = strlen(sensor_1.name);
    css_init.sensor_reading_ptr = &((&sensor_1)->strike);

    err_code = ble_css_init(&m_css, &css_init);
    APP_ERROR_CHECK(err_code);
}


/**@brief Function for handling the Connection Parameters Module.
 *
 * @details This function will be called for all events in the Connection Parameters Module that
 *          are passed to the application.
 *
 * @note All this function does is to disconnect. This could have been done by simply
 *       setting the disconnect_on_fail config parameter, but instead we use the event
 *       handler mechanism to demonstrate its use.
 *
 * @param[in] p_evt  Event received from the Connection Parameters Module.
 */
static void on_conn_params_evt(ble_conn_params_evt_t* p_evt)
{
    uint32_t err_code;

    if (p_evt->evt_type == BLE_CONN_PARAMS_EVT_FAILED)
    {
        err_code = sd_ble_gap_disconnect(m_conn_handle, BLE_HCI_CONN_INTERVAL_UNACCEPTABLE);
        APP_ERROR_CHECK(err_code);
    }
}


/**@brief Function for handling a Connection Parameters error.
 *
 * @param[in] nrf_error  Error code containing information about what went wrong.
 */
static void conn_params_error_handler(uint32_t nrf_error)
{
    APP_ERROR_HANDLER(nrf_error);
}


/**@brief Function for initializing the Connection Parameters module.
 */
static void conn_params_init(void)
{
    uint32_t               err_code;
    ble_conn_params_init_t cp_init;

    memset(&cp_init, 0, sizeof(cp_init));

    cp_init.p_conn_params = NULL;
    cp_init.first_conn_params_update_delay = FIRST_CONN_PARAMS_UPDATE_DELAY;
    cp_init.next_conn_params_update_delay = NEXT_CONN_PARAMS_UPDATE_DELAY;
    cp_init.max_conn_params_update_count = MAX_CONN_PARAMS_UPDATE_COUNT;
    cp_init.start_on_notify_cccd_handle = BLE_GATT_HANDLE_INVALID;
    cp_init.disconnect_on_fail = false;
    cp_init.evt_handler = on_conn_params_evt;
    cp_init.error_handler = conn_params_error_handler;

    err_code = ble_conn_params_init(&cp_init);
    APP_ERROR_CHECK(err_code);
}



/**@brief Function for handling the Application's BLE stack events.
 *
 * @param[in] p_ble_evt  Bluetooth stack event.
 */
static void on_ble_evt(ble_evt_t* p_ble_evt)
{
    uint32_t err_code;

    switch (p_ble_evt->header.evt_id)
    {
        case BLE_GAP_EVT_CONNECTED:
            NRF_LOG_DEBUG("BLE_GAP_EVT_CONNECTED\r\n");
            bsp_board_led_off(POWER_LED_PIN);
            err_code = bsp_indication_set(BSP_INDICATE_CONNECTED);
            APP_ERROR_CHECK(err_code);
            err_code = app_timer_stop(power_led_timer);
            APP_ERROR_CHECK(err_code);
            m_conn_handle = p_ble_evt->evt.gap_evt.conn_handle;
            break; // BLE_GAP_EVT_CONNECTED

        case BLE_GAP_EVT_DISCONNECTED:
            NRF_LOG_DEBUG("BLE_GAP_EVT_CONNECTED\r\n");
            err_code = bsp_indication_set(BSP_INDICATE_IDLE);
            APP_ERROR_CHECK(err_code);
            err_code = app_timer_start(power_led_timer, POWER_LED_TIMER_DELAY, NULL);
            APP_ERROR_CHECK(err_code);
            m_conn_handle = BLE_CONN_HANDLE_INVALID;
            break; // BLE_GAP_EVT_DISCONNECTED

        case BLE_EVT_TX_COMPLETE:
            bsp_board_led_off(POWER_LED_PIN);
            err_code = app_timer_stop(power_led_timer);
            APP_ERROR_CHECK(err_code);
            break;

        case BLE_GAP_EVT_SEC_PARAMS_REQUEST:
            // Pairing not supported
            err_code = sd_ble_gap_sec_params_reply(m_conn_handle, BLE_GAP_SEC_STATUS_PAIRING_NOT_SUPP, NULL, NULL);
            APP_ERROR_CHECK(err_code);
            break; // BLE_GAP_EVT_SEC_PARAMS_REQUEST

        case BLE_GATTS_EVT_SYS_ATTR_MISSING:
            // No system attributes have been stored.
            err_code = sd_ble_gatts_sys_attr_set(m_conn_handle, NULL, 0, 0);
            APP_ERROR_CHECK(err_code);
            break; // BLE_GATTS_EVT_SYS_ATTR_MISSING

        case BLE_GATTC_EVT_TIMEOUT:
            // Disconnect on GATT Client timeout event.
            err_code = sd_ble_gap_disconnect(p_ble_evt->evt.gattc_evt.conn_handle,
                                             BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
            APP_ERROR_CHECK(err_code);
            break; // BLE_GATTC_EVT_TIMEOUT

        case BLE_GATTS_EVT_TIMEOUT:
            // Disconnect on GATT Server timeout event.
            err_code = sd_ble_gap_disconnect(p_ble_evt->evt.gatts_evt.conn_handle,
                                             BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
            APP_ERROR_CHECK(err_code);
            break; // BLE_GATTS_EVT_TIMEOUT

        case BLE_EVT_USER_MEM_REQUEST:
            err_code = sd_ble_user_mem_reply(p_ble_evt->evt.gattc_evt.conn_handle, NULL);
            APP_ERROR_CHECK(err_code);
            break; // BLE_EVT_USER_MEM_REQUEST

        case BLE_GATTS_EVT_RW_AUTHORIZE_REQUEST:
        {
            ble_gatts_evt_rw_authorize_request_t  req;
            ble_gatts_rw_authorize_reply_params_t auth_reply;

            req = p_ble_evt->evt.gatts_evt.params.authorize_request;

            if (req.type != BLE_GATTS_AUTHORIZE_TYPE_INVALID)
            {
                if ((req.request.write.op == BLE_GATTS_OP_PREP_WRITE_REQ)     ||
                    (req.request.write.op == BLE_GATTS_OP_EXEC_WRITE_REQ_NOW) ||
                    (req.request.write.op == BLE_GATTS_OP_EXEC_WRITE_REQ_CANCEL))
                {
                    if (req.type == BLE_GATTS_AUTHORIZE_TYPE_WRITE)
                    {
                        auth_reply.type = BLE_GATTS_AUTHORIZE_TYPE_WRITE;
                    }
                    else
                    {
                        auth_reply.type = BLE_GATTS_AUTHORIZE_TYPE_READ;
                    }
                    auth_reply.params.write.gatt_status = APP_FEATURE_NOT_SUPPORTED;
                    err_code = sd_ble_gatts_rw_authorize_reply(p_ble_evt->evt.gatts_evt.conn_handle,
                                                               &auth_reply);
                    APP_ERROR_CHECK(err_code);
                }
            }
        } break; // BLE_GATTS_EVT_RW_AUTHORIZE_REQUEST

#if (NRF_SD_BLE_API_VERSION == 3)
        case BLE_GATTS_EVT_EXCHANGE_MTU_REQUEST:
            err_code = sd_ble_gatts_exchange_mtu_reply(p_ble_evt->evt.gatts_evt.conn_handle,
                                                       NRF_BLE_MAX_MTU_SIZE);
            APP_ERROR_CHECK(err_code);
            break; // BLE_GATTS_EVT_EXCHANGE_MTU_REQUEST
#endif

        default:
            // No implementation needed.
            break;
    }
}


/**@brief Function for dispatching a BLE stack event to all modules with a BLE stack event handler.
 *
 * @details This function is called from the scheduler in the main loop after a BLE stack
 *          event has been received.
 *
 * @param[in] p_ble_evt  Bluetooth stack event.
 */
static void ble_evt_dispatch(ble_evt_t* p_ble_evt)
{
    /* BLE Event handler for the Main App */
    on_ble_evt(p_ble_evt);
    /* Connection Parameters Nego handler */
    ble_conn_params_on_ble_evt(p_ble_evt);
    /* Curb strike service handler */
    ble_css_on_ble_evt(&m_css, p_ble_evt);
    /* Advertising module callback handler */
    ble_advertising_on_ble_evt(p_ble_evt);
}


/**@brief Function for initializing the BLE stack.
 *
 * @details Initializes the SoftDevice and the BLE event interrupt.
 */
static void ble_stack_init(void)
{
    uint32_t err_code;

    nrf_clock_lf_cfg_t clock_lf_cfg = NRF_CLOCK_LFCLKSRC;

    // Initialize the SoftDevice handler module.
    SOFTDEVICE_HANDLER_INIT(&clock_lf_cfg, NULL);

    ble_enable_params_t ble_enable_params;
    err_code = softdevice_enable_get_default_config(CENTRAL_LINK_COUNT,
        PERIPHERAL_LINK_COUNT,
        &ble_enable_params);
    APP_ERROR_CHECK(err_code);

    //Check the ram settings against the used number of links
    CHECK_RAM_START_ADDR(CENTRAL_LINK_COUNT, PERIPHERAL_LINK_COUNT);

    // Enable BLE stack.
#if (NRF_SD_BLE_API_VERSION == 3)
    ble_enable_params.gatt_enable_params.att_mtu = NRF_BLE_MAX_MTU_SIZE;
#endif
    err_code = softdevice_enable(&ble_enable_params);
    APP_ERROR_CHECK(err_code);

    // Subscribe for BLE events.
    err_code = softdevice_ble_evt_handler_set(ble_evt_dispatch);
    APP_ERROR_CHECK(err_code);
}


/**@brief Function for handling events from the button handler module.
 *
 * @param[in] pin_no        The pin that the event applies to.
 * @param[in] button_action The button action (press/release).
 */
static void button_event_handler(uint8_t pin_no, uint8_t button_action)
{   
     NRF_LOG_INFO("Button.\r\n");
    // TODO: uncomment this after implemented
    // uint32_t err_code;

    switch (pin_no)
    {
    case LEDBUTTON_BUTTON_PIN:
        NRF_LOG_INFO("Send button state change.\r\n");
        //FIXME: Remove comment after tested the logic
        // err_code = ble_lbs_on_button_change(&m_css, button_action);
        // if (err_code != NRF_SUCCESS &&
        //     err_code != BLE_ERROR_INVALID_CONN_HANDLE &&
        //     err_code != NRF_ERROR_INVALID_STATE)
        // {
        //     APP_ERROR_CHECK(err_code);
        // }
        break;

    default:
        APP_ERROR_HANDLER(pin_no);
        break;
    }
}


/**@brief Function for initializing the button handler module.
 */
static void buttons_init(void)
{
    uint32_t err_code;

    //The array must be static because a pointer to it will be saved in the button handler module.
    static app_button_cfg_t buttons[] =
    {
        {LEDBUTTON_BUTTON_PIN, false, BUTTON_PULL, button_event_handler}
    };

    err_code = app_button_init(
        buttons,
        sizeof(buttons) / sizeof(buttons[0]),
        BUTTON_DETECTION_DELAY
    );
    APP_ERROR_CHECK(err_code);
}


// /**@brief Function for the Power Manager.
//  */
// static void power_manage(void)
// {
//     uint32_t err_code = sd_app_evt_wait();

//     APP_ERROR_CHECK(err_code);
// }

void check_sensor_1_val() {

    if (new_val_1) {
        uint32_t err_code;
        unsigned long avg, timestamp, time_ms;
        long reading, grad_new, delta_p;

        new_val_1 = 0;

        timestamp = getTicks32();
        reading = hx710_read(&hx710_1);
        // NRF_LOG_DEBUG("Sensor 1 output: %d\r\n", reading);
        if (reading >= 0) {
            moving_avg_push(&avg_arr_1, reading);
            avg = moving_avg_calc(&avg_arr_1);
            time_ms = ((long)timestamp - (long)(&sensor_1)->last_read_timestamp) * 1000 / TIMER_TICKS_PER_SECOND;
            delta_p = ((long)avg - (long)(&sensor_1)->prev_avg);
            grad_new = delta_p / (long)time_ms;

            (&sensor_1)->prev_avg = avg;
            (&sensor_1)->last_read_timestamp = timestamp;


            if (is_init) {
                NRF_LOG_DEBUG("sensor init\r\n");
                nrf_drv_gpiote_in_event_enable(HX710_1_DAT, true);
                return;
            }

            if ((grad_new >= GRAD && (&sensor_1)->new_latent_state) || (grad_new < GRAD && !(&sensor_1)->new_latent_state)) {
                if ((&sensor_1)->latent_state_cnt < TRIGGER_SAMPLES) {
                    (&sensor_1)->latent_state_cnt++;
                }

                if ((&sensor_1)->latent_state_cnt == TRIGGER_SAMPLES) {
                    if ((&sensor_1)->strike != (&sensor_1)->new_latent_state) {
                        if ((&sensor_1)->new_latent_state) {
                            NRF_LOG_INFO("STRIKE 1 - time: %d, reading: %d, avg: %d, delta_p: %d, grad: %d\r\n", timestamp, reading, avg, delta_p, grad_new);
                            bsp_board_led_on(STRIKE_LED_PIN);
                            err_code = app_timer_start(strike_led_timer, STRIKE_LED_TIMER_DELAY, NULL);
                            APP_ERROR_CHECK(err_code);
                        }

                        err_code = ble_css_on_sensor_change(&m_css, (&sensor_1)->new_latent_state);
                        if (err_code != NRF_SUCCESS &&
                            err_code != BLE_ERROR_INVALID_CONN_HANDLE &&
                            err_code != NRF_ERROR_INVALID_STATE)
                        {
                            APP_ERROR_CHECK(err_code);
                        }
                        (&sensor_1)->strike = (&sensor_1)->new_latent_state;
                    }
                }
            }
            else {
                (&sensor_1)->new_latent_state = grad_new >= GRAD;
                (&sensor_1)->latent_state_cnt = 1;
            }
        }
        nrf_drv_gpiote_in_event_enable(HX710_1_DAT, true);
    }
}

void check_sensor_2_val() {

    if (new_val_2) {
        uint32_t err_code;
        unsigned long avg, timestamp, time_ms;
        long reading, grad_new, delta_p;

        new_val_2 = 0;
        timestamp = getTicks32();
        reading = hx710_read(&hx710_2);
        // NRF_LOG_DEBUG("Sensor 2 output: %d\r\n", reading);
        if (reading >= 0) {
            moving_avg_push(&avg_arr_2, reading);
            avg = moving_avg_calc(&avg_arr_2);
            time_ms = ((long)timestamp - (long)(&sensor_2)->last_read_timestamp) * 1000 / TIMER_TICKS_PER_SECOND;
            delta_p = ((long)avg - (long)(&sensor_2)->prev_avg);
            grad_new = delta_p / (long)time_ms;

            (&sensor_2)->prev_avg = avg;
            (&sensor_2)->last_read_timestamp = timestamp;


            if (is_init) {
                NRF_LOG_DEBUG("sensor init\r\n");
                nrf_drv_gpiote_in_event_enable(HX710_2_DAT, true);
                return;
            }

            if ((grad_new >= GRAD && (&sensor_2)->new_latent_state) || (grad_new < GRAD && !(&sensor_2)->new_latent_state)) {
                if ((&sensor_2)->latent_state_cnt < TRIGGER_SAMPLES) {
                    (&sensor_2)->latent_state_cnt++;
                }

                if ((&sensor_2)->latent_state_cnt == TRIGGER_SAMPLES) {
                    if ((&sensor_2)->strike != (&sensor_2)->new_latent_state) {
                        if ((&sensor_2)->new_latent_state) {
                            NRF_LOG_INFO("STRIKE 2 - time: %d, reading: %d, avg: %d, delta_p: %d, grad: %d\r\n", timestamp, reading, avg, delta_p, grad_new);
                            bsp_board_led_on(STRIKE_LED_PIN);
                            err_code = app_timer_start(strike_led_timer, STRIKE_LED_TIMER_DELAY, NULL);
                            APP_ERROR_CHECK(err_code);
                        }

                        err_code = ble_css_on_sensor_change(&m_css, (&sensor_2)->new_latent_state);
                        if (err_code != NRF_SUCCESS &&
                            err_code != BLE_ERROR_INVALID_CONN_HANDLE &&
                            err_code != NRF_ERROR_INVALID_STATE)
                        {
                            APP_ERROR_CHECK(err_code);
                        }
                        (&sensor_2)->strike = (&sensor_2)->new_latent_state;
                    }
                }
            }
            else {
                (&sensor_2)->new_latent_state = grad_new >= GRAD;
                (&sensor_2)->latent_state_cnt = 1;
            }
        }
        new_val_1 = 0;
        nrf_drv_gpiote_in_event_enable(HX710_2_DAT, true);
    }
}


/**
 * @brief Function for application main entry.
 */

int main(void)
{
    ret_code_t err_code;


    // Initialize hardware interfaces
    timers_init();

    // Initialize logger unit
    err_code = NRF_LOG_INIT(getTicks32);
    APP_ERROR_CHECK(err_code);

    gpio_init();
    leds_init();

    // Initialize pressure sensor
    hx710_init(&hx710_1);
    hx710_init(&hx710_2);


    buttons_init();

    NRF_LOG_DEBUG("Init UART\r\n");
    uart_init();


    ble_stack_init();
    gap_params_init();
    services_init();
    advertising_init();
    conn_params_init();

    // Init serial device

    NRF_LOG_DEBUG("Toast UART\r\n");
    // uint8_t toast[] = "Welcome\r\n";
    // for (int i = 0; i < (sizeof(toast) / sizeof(uint8_t)); i++) {
    //     while (app_uart_put(toast[i]) != NRF_SUCCESS);
    // }

    // Start Curb Strike Service execution.
    NRF_LOG_INFO("Blinky Start!\r\n");
    err_code = ble_advertising_start(BLE_ADV_MODE_FAST);
    APP_ERROR_CHECK(err_code);

    err_code = app_timer_start(sensor_init_timer, SENSOR_INIT_TIMER_DELAY, NULL);
    APP_ERROR_CHECK(err_code);
    is_init = 1;                                                                    /* Set the sensor init on */
    
    /* Enable HX710 data interrupt */
    nrf_drv_gpiote_in_event_enable(HX710_1_DAT, true);
    nrf_drv_gpiote_in_event_enable(HX710_2_DAT, true);

    // Enter main loop.
    for (;;)
    {   
        // /**
        //  * Process the logs to be printed, and if the logs are not deferred,
        //  * wait for an application event to take place.
        //  * Not to be used for now
        // */
        // if (NRF_LOG_PROCESS() == false)
        // {
        //     power_manage();
        // }

        check_sensor_1_val();
        check_sensor_2_val();


    }
}