#ifndef _MOVING_AVG_H_
#define _MOVING_AVG_H_

#define SAMPLE_SIZE 40    /* Number of samples for the averaging function window */

/*  Moving averaging struct for curb strike detection */
typedef struct {
  unsigned long arr[SAMPLE_SIZE];
  /* Index at which the next value should be in */
  int index;
  /* Flag more than 0 when the arr is full */
  int full;
  /* Current average value */
  unsigned long avg;
} moving_avg_t;

/**
 * Initialize the Moving Averaging Struct with 
 * adequate values.
 * 
*/
void moving_avg_init(moving_avg_t* init);


/**
 * Push a new value to the array. If the 
 * array is full, the first value of the array
 * is pushed off the array to maintain a moving
 * averaging window.
 * 
*/
void moving_avg_push(moving_avg_t* data_format, unsigned long val);

/**
 * Calculate the moving average of the value 
 * based on the elements in the array. It is 
 * aware of the unpopuated elements of the 
 * array.
 * 
*/
unsigned long moving_avg_calc(moving_avg_t* data_format);

#endif /* _MOVING_AVG_H_ */