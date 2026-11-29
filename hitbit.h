#ifndef HITBIT_H
#define HITBIT_H

#include "FreeRTOS.h"
#include "semphr.h"

extern int hb;
extern SemaphoreHandle_t xHbSem;
extern SemaphoreHandle_t xButtonSem;

void vTaskHitBit(void *pvParameters);

#endif
