#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "C12832.h"
#include "LM75B.h"

Serial pc(USBTX, USBRX);
C12832 lcd(p5, p7, p6, p8, p11);
LM75B sensor(p28, p27);
PwmOut red(p23);
PwmOut green(p24);
PwmOut blue(p25);

QueueHandle_t xLcdQueue;
QueueHandle_t xTempQueue;
QueueHandle_t xConsoleQueue;
SemaphoreHandle_t xMmMutex;

int pmon = 5;
int tala = 3;
int tlow = 15;
int thigh = 30;

float tmax = -1000;
float tmin = 1000;
time_t tmax_t;
time_t tmin_t;

struct lcd_msg {
    int type;
    float temp;
};

extern void monitor(void);

/*-------------------------------------------------------------------------+
| Function: my_fgets        (called from my_getline / monitor) 
+--------------------------------------------------------------------------*/ 
char* my_fgets (char* ln, int sz, FILE* f)
{
//  fgets(line, MAX_LINE, stdin);
//  pc.gets(line, MAX_LINE);
  int i; char c;
  for(i=0; i<sz-1; i++) {
      c = pc.getc();
      ln[i] = c;
      if ((c == '\n') || (c == '\r')) break;
  }
  ln[i] = '\0';

  return ln;
}

void vTask1( void *pvParameters ) {
    for( ;; ) {
        monitor();
    }
}


/* RTC ISR: tell LCD task that one second has passed */
void vRtcIsr(void) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    struct lcd_msg m;

    m.type = 0;
    LPC_RTC->ILR = 1;
    xQueueSendFromISR(xLcdQueue, &m, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* Show temperature on RGB LED (blue low, red high) */
void set_led(float t) {
    float mid = (tlow + thigh) / 2.0;
    float x;
    float r = 0, g = 0, b = 0;

    if (t <= tlow) {
        b = 1;
    } else if (t >= thigh) {
        r = 1;
    } else if (t < mid) {
        x = (t - tlow) / (mid - tlow);
        g = x;
        b = 1 - x;
    } else {
        x = (t - mid) / (thigh - mid);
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

/* Temperature task: read on request or every pmon seconds */
void vTaskTemp(void *pvParameters) {
    int v_n;
    BaseType_t r;
    struct lcd_msg m;
    TickType_t delay;
    red.period(0.001);
    m.type = 1;
    m.temp = sensor.read();
    set_led(m.temp);
    set_mm(m.temp);
    xQueueSend(xLcdQueue, &m, 0);

    for (;;) {
        if (pmon < 1){
            delay = portMAX_DELAY;
        }else{
            delay = pmon * 1000;
        }

        r = xQueueReceive(xTempQueue, &v_n, delay);
        if(v_n == -1 && r == pdTRUE){
            continue;
        }
        m.type = 1;
        m.temp = sensor.read();
        set_led(m.temp);
        set_mm(m.temp);
        xQueueSend(xLcdQueue, &m, 0);
        if (r == pdTRUE) {
            xQueueSend(xConsoleQueue, &m.temp, 0);
        }
    }
}

/* LCD task */
void vTaskLcd(void *pvParameters) {
    struct lcd_msg m;
    time_t current_time;
    struct tm c_time;

    lcd.cls();

    LPC_RTC->AMR = 0xFF;
    LPC_RTC->CIIR = 1;
    LPC_RTC->ILR = 3;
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
        } else {
            lcd.locate(0, 20);
            lcd.printf("T(C)= %4.1f", m.temp);
        }
    }
}

/* Reset RTC if the starting value is invalid after a power loss */
void vRtcInit(void) {
    if ((LPC_RTC->CCR & 0x03) != 0x01 || time(NULL) == 0) {
        set_time(0);
    }
}

int main( void ) {

    pc.baud(115200);
    vRtcInit();

    xLcdQueue = xQueueCreate( 5, sizeof( struct lcd_msg ) );
    xTempQueue = xQueueCreate( 1, sizeof( int ) );
    xConsoleQueue = xQueueCreate( 1, sizeof( float ) );
    xMmMutex = xSemaphoreCreateMutex();

    xTaskCreate( vTask1, "Task 1", 2*configMINIMAL_STACK_SIZE, NULL, 1, NULL );
    xTaskCreate( vTaskTemp, "Temp", 2*configMINIMAL_STACK_SIZE, NULL, 2, NULL );
    xTaskCreate( vTaskLcd, "LCD", 4*configMINIMAL_STACK_SIZE, NULL, 3, NULL );
    
    vTaskStartScheduler();

    for( ;; );
    return 0;
}
