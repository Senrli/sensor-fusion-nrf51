/**
 * Timestamp reading module. Use in conjunction with the amended nrf51 SDK app_timer module.
 * 
 * Adapted from https://devzone.nordicsemi.com/f/nordic-q-a/29013/best-way-to-implement-system-clock-on-nrf51 and
 *  https://gist.github.com/clemtaylor/26da578862ffe083bf72
 * 
*/

#ifndef _TIMESTAMP_H_
#define _TIMESTAMP_H_

#include "nrf.h"

#define TIMER_TICKS_PER_SECOND 32768
#define RTC_TICKS_BITS 24
#define TIMER_PRESCALER 0

typedef struct
{
    int32_t seconds;       // seconds (signed for delta) 
    int32_t ticks;         // in TIMESTAMP_TICKS_PER_SECOND 
} timestamp_t;

/**
 * Get the current timestamp of the system to the timestamp_t struct.
 * Current time = seconds + ticks
 * 
*/
void timestampGet(timestamp_t *ts);

/* getTicks32: Convert overflow count and ticks to a 32 bit value 
 *    Note: This rolls over every 36 hours, 35 minutes, 2 seconds for 32768Hz RTC. 
 *    Note: This is in RTC ticks, not timestamp_t.ticks which are always 32768Hz. 
 */
uint32_t getTicks32(void);

/* getTicks64: Convert overflow count and ticks to a 64 bit monotonic value 
 *    Note: This is in RTC ticks, not timestamp_t.ticks which are always 32768Hz. 
 */
int64_t getTicks64(void);

#endif /* _TIMESTAMP_H_ */