#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "C12832.h"
#include "lcd.h"
#include "temp.h"
#include "rtc.h"

C12832 lcd(p5, p7, p6, p8, p11);

QueueHandle_t xLcdQueue;

/* LCD task */
void vTaskLcd(void *pvParameters) {
    struct lcd_msg m;
    time_t current_time;
    struct tm c_time;
    int bx = 111;
    int by = 15;
    int bl_rect_off = 0;

    lcd.cls();
    lcd.locate(0, 10);
    lcd.printf("A:");
    lcd.fillcircle(111, 15, 1, 1);
    lcd.pixel(111, 15, 1);
    lcd.rect(96, 0, 127, 31, 1);

    LPC_RTC->CIIR = 1;
    LPC_RTC->ILR = 0x03;
    NVIC_SetVector(RTC_IRQn, (uint32_t)vRtcIsr);
    NVIC_SetPriority(RTC_IRQn, 5);
    NVIC_EnableIRQ(RTC_IRQn);

    for (;;) {
        xQueueReceive(xLcdQueue, &m, portMAX_DELAY);
        if (m.type == 0) {
            current_time = time(NULL);
            localtime_r(&current_time, &c_time);
            lcd.locate(0, 0);
            lcd.printf("%02d:%02d:%02d", c_time.tm_hour, c_time.tm_min, c_time.tm_sec);
            lcd.locate(13, 10);
            if (alac == 1) {
                lcd.printf("C");
            } else {
                lcd.printf(" ");
            }
            lcd.locate(24, 10);
            if (alat == 1) {
                lcd.printf("T");
            } else {
                lcd.printf(" ");
            }
        } else if (m.type == 1) {
            lcd.locate(0, 20);
            lcd.printf("T(C)= %4.1f", m.temp);
        } else if (m.type == 2) {
            if (bl_rect_off == 1) {
                lcd.rect(96, 0, 127, 31, 1);
                bl_rect_off = 0;
            }
            lcd.circle(bx, by, 3, 0);
            lcd.fillcircle(111, 15, 1, 1);
            lcd.pixel(111, 15, 1);
            bx = m.x;
            by = m.y;
            lcd.circle(bx, by, 3, 1);
        } else if (m.type == 3) {
            lcd.fillrect(96, 0, 127, 31, 0);
            bl_rect_off = 1;
        }
    }
}
