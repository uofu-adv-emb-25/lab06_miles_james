#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

// This example uses a common include to avoid repetition
#include "FreeRTOSConfig_examples_common.h"

#define configRUN_TIME_COUNTER_TYPE uint64_t

#ifdef __cplusplus
extern "C" { uint64_t time_us_64(void); }
#else
uint64_t time_us_64(void);
#endif

#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS()    /* no-op */
#define portGET_RUN_TIME_COUNTER_VALUE()            time_us_64()

#endif
