#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "hitbit.h"

InterruptIn button(p14);
DigitalOut led[4] = {LED1, LED2, LED3, LED4};

int hb = 0;
SemaphoreHandle_t xHbSem;
SemaphoreHandle_t xButtonSem;

/* Button ISR: notify hit bit task */
void vButtonIsr(void) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(xButtonSem, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* Hit bit game task */
void vTaskHitBit(void *pvParameters) {
    int b[4] = {1, 0, 1, 0};
    int t;
    int i;
    int n;
    BaseType_t r;
    int delay = 500;

    NVIC_SetPriority(EINT3_IRQn, 5);
    button.rise(&vButtonIsr);

    for (;;) {
        if (hb == 0) {
            for (i = 0; i < 4; i++) {
                led[i] = 0;
            }
            b[0] = 1;
            b[1] = 0;
            b[2] = 1;
            b[3] = 0;
            xSemaphoreTake(xHbSem, portMAX_DELAY);
            xSemaphoreTake(xButtonSem, 0);
            for (i = 0; i < 4; i++) {
                led[i] = b[i];
            }
        }

        r = xSemaphoreTake(xButtonSem, delay);

        if (r == pdTRUE) {
            vTaskDelay(20);
            xSemaphoreTake(xButtonSem, 0);
            if (button.read() == 0) {
                continue;
            }
            if (b[3] == 1) {
                b[3] = 0;
            } else {
                b[3] = 1;
            }
        }

        t = b[3];
        b[3] = b[2];
        b[2] = b[1];
        b[1] = b[0];
        b[0] = t;

        for (i = 0; i < 4; i++) {
            led[i] = b[i];
        }

        if (b[0] + b[1] + b[2] + b[3] == 0) {
            for (n = 0; n < 3; n++) {
                for (i = 0; i < 4; i++) {
                    led[i] = 1;
                }
                vTaskDelay(300);
                for (i = 0; i < 4; i++) {
                    led[i] = 0;
                }
                vTaskDelay(300);
            }
            b[0] = 1;
            b[1] = 0;
            b[2] = 1;
            b[3] = 0;
            for (i = 0; i < 4; i++) {
                led[i] = b[i];
            }
            xSemaphoreTake(xButtonSem, 0);
        }
    }
}
