#ifndef BUBBLE_H
#define BUBBLE_H

#include "FreeRTOS.h"
#include "semphr.h"

extern int bl;
extern SemaphoreHandle_t xBlSem;

void vTaskBubble(void *pvParameters);

#endif
