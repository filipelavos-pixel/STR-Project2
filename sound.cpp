#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "sound.h"

PwmOut buzzer(p26);
AnalogIn pot1(p19);
AnalogIn pot2(p20);

SemaphoreHandle_t xAlarmSem;

int tala = 3;
int cs = 0;

/* Sound task: buzzer for tala seconds, pots tune it if cs */
void vTaskSound(void *pvParameters) {
    float per = 0.001;
    float duty = 0.5;
    float p;
    int i, n;

    for (;;) {
        xSemaphoreTake(xAlarmSem, portMAX_DELAY);
        n = tala * 20;
        for (i = 0; i < n; i++) {
            if (cs == 1) {
                p = 1.0 / (200 + pot1.read() * 5800);
                if (p - per > 0.00005 || per - p > 0.00005) {
                    per = p;
                    buzzer.period(per);
                }
                duty = pot2.read() * 0.5;
            }
            buzzer = duty;
            vTaskDelay(50);
        }
        buzzer = 0;
    }
}
