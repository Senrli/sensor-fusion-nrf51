#ifndef _SENSOR_H_
#define _SENSOR_H_

#include "nrf.h"
#include "hx710.h"
#include "moving_avg.h"

typedef struct  {
    hx710_t * sensor;
    char * name;
    moving_avg_t * avg_arr;                 /* Moving average array */
    unsigned long last_read_timestamp;      /* Timestamp at which the last read event occured */
    unsigned long prev_avg;                 /* Previous average value measured */
    uint8_t strike;                         /* Value bigger than 0 if curb struck */
} sensor_t;


#endif /* _STRIKE_DETECT_H_ */