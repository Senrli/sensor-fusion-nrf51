#ifndef _SENSOR_H_
#define _SENSOR_H_

#include "nrf.h"
#include "hx710.h"
#include "moving_avg.h"

/* Definitions for curb strike detection logic */
#define GRAD 400          /* Set gradient for the triggering */

#define TRIGGER_SAMPLES 8  /* Number of consecutive samples a reading needs to have before it is considered real triggered */

#define STRIKE_STR      "   STRIKE"
#define NO_STRIKE_STR   "NO STRIKE"
typedef struct  {
    hx710_t * sensor;
    char * name;
    moving_avg_t * avg_arr;                 /* Moving average array */
    unsigned long last_read_timestamp;      /* Timestamp at which the last read event occured */
    unsigned long prev_avg;                 /* Previous average value measured */
    uint8_t strike;                         /* Value bigger than 0 if curb struck */
    uint8_t new_latent_state;               /* State at which the previous reading calculated but not confirmed */
    uint8_t latent_state_cnt;               /* Time at which the latent state had appeared, capped at TRIGGER_SAMPLES counts */
} sensor_t;


#endif /* _STRIKE_DETECT_H_ */