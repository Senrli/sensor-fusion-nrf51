#include "moving_avg.h"

void moving_avg_init(moving_avg_t* init) {
  int i;
  for (i = 0; i < SAMPLE_SIZE; i++) {
    init->arr[i] = 0UL;
  }
  init->full = 0;
  init->index = 0;
}

void moving_avg_push(moving_avg_t* data_format, unsigned long val) {
  data_format->arr[data_format->index] = val;
  if (data_format->index == SAMPLE_SIZE - 1) {
    data_format->index = 0;
    data_format->full = 1;
  } else {
    data_format->index += 1;
  }
}

unsigned long moving_avg_calc(moving_avg_t* data_format) {
  int i;
  unsigned long sum = 0;
  if (data_format->full) {
    for (i = 0; i < SAMPLE_SIZE; i++) {
      sum += data_format->arr[i];
    }
    return sum / SAMPLE_SIZE;
  } else {
    for (i = 0; i < data_format->index + 1; i++) {
      sum += data_format->arr[i];
    }
    return sum / (data_format->index + 1);
  }
}

