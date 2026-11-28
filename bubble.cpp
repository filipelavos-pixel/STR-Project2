#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "MMA7660.h"
#include "bubble.h"
#include "lcd.h"
#include "temp.h"

MMA7660 acc(p28, p27);

int bl = 1;
SemaphoreHandle_t xBlSem;

/* Bubble level task: send bubble position to LCD */
void vTaskBubble(void *pvParameters) {
    float d[3];
    struct lcd_msg m;

    m.type = 2;

    for (;;) {
        if (bl == 0) {
            m.type = 3;
            xQueueSend(xLcdQueue, &m, portMAX_DELAY);
            xSemaphoreTake(xBlSem, portMAX_DELAY);
            m.type = 2;
        }

        xSemaphoreTake(xI2cMutex, portMAX_DELAY);
        acc.readData(d);
        xSemaphoreGive(xI2cMutex);

        m.x = 111 - (int)(20 * d[0]);
        m.y = 15 - (int)(20 * d[1]);

        if (m.x < 101) {
            m.x = 101;
        }
        if (m.x > 121) {
            m.x = 121;
        }
        if (m.y < 5) {
            m.y = 5;
        }
        if (m.y > 25) {
            m.y = 25;
        }

        xQueueSend(xLcdQueue, &m, 0);
        vTaskDelay(100);
    }
}
