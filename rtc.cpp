#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "rtc.h"
#include "lcd.h"
#include "sound.h"

int alac = 0;

/* RTC ISR: one second tick to LCD, alarm clock to sound task */
void vRtcIsr(void) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    struct lcd_msg m;
    int ilr = LPC_RTC->ILR;

    if (ilr & 2) {
        LPC_RTC->ILR = 2;
        if (alac == 1) {
            xSemaphoreGiveFromISR(xAlarmSem, &xHigherPriorityTaskWoken);
        }
    }
    if (ilr & 1) {
        LPC_RTC->ILR = 1;
        m.type = 0;
        xQueueSendFromISR(xLcdQueue, &m, &xHigherPriorityTaskWoken);
    }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* Reset RTC if invalid and set initial alarm clock time */
void vRtcInit(void) {
    if ((LPC_RTC->CCR & 0x03) != 0x01 || time(NULL) == 0) {
        set_time(0);
    }
    LPC_RTC->ALHOUR = 12;
    LPC_RTC->ALMIN = 0;
    LPC_RTC->ALSEC = 0;
    LPC_RTC->AMR = 0xF8;
}
