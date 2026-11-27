#ifndef SOUND_H
#define SOUND_H

#include "FreeRTOS.h"
#include "semphr.h"

extern int tala;
extern int cs;
extern SemaphoreHandle_t xAlarmSem;

void vTaskSound(void *pvParameters);

#endif
