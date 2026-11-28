#ifndef TEMP_H
#define TEMP_H

#include <time.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

extern int pmon;
extern int tlow, thigh;
extern int alat;
extern float tmax, tmin;
extern time_t tmax_t, tmin_t;
extern SemaphoreHandle_t xThMutex;
extern SemaphoreHandle_t xMmMutex;
extern SemaphoreHandle_t xI2cMutex;
extern QueueHandle_t xTempQueue;
extern QueueHandle_t xConsoleQueue;

void vTaskTemp(void *pvParameters);

#endif
