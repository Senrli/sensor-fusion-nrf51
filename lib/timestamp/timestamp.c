#include "timestamp.h"
#include "app_timer.h"

void timestampGet(timestamp_t *ts)
{
    uint32_t overflow, ticks, s, t;

    app_timer_ticks(&overflow, &ticks);

    s = ticks / TIMER_TICKS_PER_SECOND; // becomes >> 
    t = ticks % TIMER_TICKS_PER_SECOND; // becomes & 

    ts->seconds =
        overflow * ((1 << RTC_TICKS_BITS) / TIMER_TICKS_PER_SECOND) + s;
    ts->ticks = t * (TIMER_PRESCALER + 1); // timestamp_t.ticks always mod 32768 
}

/* getTicks32: Convert overflow count and ticks to a 32 bit value 
 *    Note: This rolls over every 36 hours, 35 minutes, 2 seconds for 32768Hz RTC. 
 *    Note: This is in RTC ticks, not timestamp_t.ticks which are always 32768Hz. 
 */
uint32_t getTicks32(void)
{
    uint32_t overflow, ticks;
    uint32_t count;
 
    app_timer_ticks(&overflow, &ticks);
   
    count = (overflow << RTC_TICKS_BITS) + ticks;
 
    return count;
}
 
/* getTicks64: Convert overflow count and ticks to a 64 bit monotonic value 
 *    Note: This is in RTC ticks, not timestamp_t.ticks which are always 32768Hz. 
 */
int64_t getTicks64(void)
{
    uint32_t overflow, ticks;
    int64_t count;
 
    app_timer_ticks(&overflow, &ticks);
 
    count = (((int64_t) overflow) << RTC_TICKS_BITS) + ticks;
 
    return count;
}
