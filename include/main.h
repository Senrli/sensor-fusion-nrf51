#ifndef __MAIN_H__
#define __MAIN_H__

#include <stdint.h>
#include <string.h>
#include "nordic_common.h"
#include "nrf.h"
#include "app_error.h"
#include "ble.h"
#include "ble_hci.h"
#include "ble_srv_common.h"
#include "ble_advdata.h"
#include "ble_conn_params.h"
#include "softdevice_handler.h"
#include "app_timer.h"
#include "app_button.h"
#include "ble_lbs.h"
#include "bsp.h"
#include "ble_gap.h"

#define NRF_LOG_MODULE_NAME "APP"
#include "nrf_log.h"
#include "nrf_log_ctrl.h"

/* Included from twi_scanner */
#include "app_util_platform.h"
#include "var.h"
#include "ssd1306.h"

/* For IO imports */ 
#include "io.h"

/* For UART Imports */
#include "app_uart.h"

/*  HX710 driver */
#include "hx710.h"


#define APP_TIMER_PRESCALER             0                                           /**< Value of the RTC1 PRESCALER register. */
#define APP_TIMER_MAX_TIMERS            6                                           /**< Maximum number of simultaneously created timers. */
#define APP_TIMER_OP_QUEUE_SIZE         4                                           /**< Size of timer operation queues. */
#define APP_TIMER_CLOCK_FREQ            32768                                       /**< Clock speed of timer signal. */

    /** 
    TWI Initialisation used for TWI_Scanner
*/


/* TWI instance ID. */
#define TWI_INSTANCE_ID     0

/* Number of possible TWI addresses. */
#define TWI_ADDRESSES      127

/* Enable each sensor module as a set */
#define SENSOR_1_EN         1
#define SENSOR_2_EN         1
#define SENSOR_3_EN         1

#if SENSOR_1_EN > 0
/* Sensor struct for the hx710 sensor set 1 */
extern const hx710_t hx710_1;
#endif

#if SENSOR_2_EN > 0
/* Sensor struct for the hx710 sensor set 2 */
extern const hx710_t hx710_2;
#endif

#if SENSOR_3_EN > 0
/* Sensor struct for the hx710 sensor set 3 */
extern const hx710_t hx710_3;
#endif

/* TWI instance. */
extern const nrf_drv_twi_t m_twi;

/* Indicates if operation on TWI has ended. */
extern volatile bool m_xfer_done;

/* Saves the previous TWI operation result. */
static volatile nrf_drv_twi_evt_type_t m_xfer_result;


#endif // __MAIN_H__