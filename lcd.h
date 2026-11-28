#ifndef LCD_H
#define LCD_H

#include "FreeRTOS.h"
#include "queue.h"

struct lcd_msg {
    int type;
    float temp;
    int x;
    int y;
};

extern QueueHandle_t xLcdQueue;

void vTaskLcd(void *pvParameters);

#endif
