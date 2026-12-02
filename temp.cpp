#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "LM75B.h"
#include "temp.h"
#include "lcd.h"
#include "sound.h"

LM75B sensor(p28, p27);
PwmOut red(p23);
PwmOut green(p24);
PwmOut blue(p25);

QueueHandle_t xTempQueue;
QueueHandle_t xConsoleQueue;
SemaphoreHandle_t xMmMutex;
SemaphoreHandle_t xThMutex;
SemaphoreHandle_t xI2cMutex;

int pmon = 5;
int tlow = 15;
int thigh = 30;
int alat = 0;

float tmax = -1000;
float tmin = 1000;
time_t tmax_t;
time_t tmin_t;

/* Show temperature on RGB LED (blue low, red high) */
void set_led(float t) {
    int tl, th;
    float mid;
    float x;
    float r = 0, g = 0, b = 0;

    xSemaphoreTake(xThMutex, portMAX_DELAY);
    tl = tlow;
    th = thigh;
    xSemaphoreGive(xThMutex);

    mid = (tl + th) / 2.0;

    if (t <= tl) {
        b = 1;
    } else if (t >= th) {
        r = 1;
    } else if (t < mid) {
        x = (t - tl) / (mid - tl);
        g = x;
        b = 1 - x;
    } else {
        x = (t - mid) / (th - mid);
        r = x;
        g = 1 - x;
    }

    red = 1.0 - r;
    green = 1.0 - g;
    blue = 1.0 - b;
}

/* Update max/min records with a new temperature */
void set_mm(float t) {
    time_t c_time = time(NULL);

    xSemaphoreTake(xMmMutex, portMAX_DELAY);
    if (t > tmax) {
        tmax = t;
        tmax_t = c_time;
    }
    if (t < tmin) {
        tmin = t;
        tmin_t = c_time;
    }
    xSemaphoreGive(xMmMutex);
}

/* Signal sound task if temperature alarm occurs */
void check_alarm(float t) {
    int tl, th;

    xSemaphoreTake(xThMutex, portMAX_DELAY);
    tl = tlow;
    th = thigh;
    xSemaphoreGive(xThMutex);

    if (alat == 1 && (t < tl || t > th)) {
        xSemaphoreGive(xAlarmSem);
    }
}

/* Temperature task: read on request or every pmon seconds */
void vTaskTemp(void *pvParameters) {
    int v_n;
    BaseType_t r;
    struct lcd_msg m;
    TickType_t delay, now, last, wait;
    red.period(0.001);
    m.type = 1;
    xSemaphoreTake(xI2cMutex, portMAX_DELAY);
    m.temp = sensor.read();
    xSemaphoreGive(xI2cMutex);
    set_led(m.temp);
    set_mm(m.temp);
    check_alarm(m.temp);
    xQueueSend(xLcdQueue, &m, 0);
    last = xTaskGetTickCount();

    for (;;) {
        if (pmon < 1) {
            wait = portMAX_DELAY;
        } else {
            delay = pmon * 1000;
            now = xTaskGetTickCount();
            if (now - last >= delay) {
                wait = 0;
            } else {
                wait = delay - (now - last);
            }
        }

        r = xQueueReceive(xTempQueue, &v_n, wait);
        if (r == pdFALSE) {
            last = xTaskGetTickCount();
        }
        if (v_n == -1 && r == pdTRUE) {
            continue;
        }
        m.type = 1;
        xSemaphoreTake(xI2cMutex, portMAX_DELAY);
        m.temp = sensor.read();
        xSemaphoreGive(xI2cMutex);
        set_led(m.temp);
        set_mm(m.temp);
        check_alarm(m.temp);
        xQueueSend(xLcdQueue, &m, 0);
        if (r == pdTRUE) {
            xQueueSend(xConsoleQueue, &m.temp, 0);
        }
    }
}
