#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "C12832.h"

DigitalOut led1(LED1);
DigitalOut led2(LED2);
Serial pc(USBTX, USBRX);
C12832 lcd(p5, p7, p6, p8, p11);

QueueHandle_t xQueue;
QueueHandle_t xLcdQueue;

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
int32_t lValueToSend;
BaseType_t xStatus;
    led1 = 1;
    for( ;; ) {
        lValueToSend = 201;
        xStatus = xQueueSend( xQueue, &lValueToSend, 0 );
        monitor(); //does not return
        led1 = !led1;
    }
}

void vTask2( void *pvParameters ) {
int32_t lReceivedValue;
BaseType_t xStatus;

    led2 = 1;
    printf("Hello from mbed -- FreeRTOS / cmd\n");
    for( ;; ) {
        vTaskDelay( 1000 );
        xStatus = xQueueReceive( xQueue, &lReceivedValue, 1000 );
        if( xStatus == pdPASS ) {
            printf( "Received = %ld\n", lReceivedValue );
        }
        led2 = !led2;
    }
}

/* RTC ISR: tell LCD task that one second has passed */
void vRtcIsr(void) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    int v_n = 0;

    LPC_RTC->ILR = 1;
    xQueueSendFromISR(xLcdQueue, &v_n, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* LCD task */
void vTaskLcd(void *pvParameters) {
    int v_n;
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
        xQueueReceive(xLcdQueue, &v_n, portMAX_DELAY);
        current_time = time(NULL);
        localtime_r(&current_time, &c_time);
        lcd.locate(0, 0);
        lcd.printf("%02d:%02d:%02d", c_time.tm_hour, c_time.tm_min, c_time.tm_sec);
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

    xLcdQueue = xQueueCreate( 5, sizeof( int ) );

    xTaskCreate( vTaskLcd, "LCD", 4*configMINIMAL_STACK_SIZE, NULL, 3, NULL );
    
    vTaskStartScheduler();

    for( ;; );
    return 0;
}
