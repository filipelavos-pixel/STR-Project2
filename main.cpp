#include "mbed.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "lcd.h"
#include "temp.h"
#include "sound.h"
#include "rtc.h"
#include "bubble.h"
#include "hitbit.h"

Serial pc(USBTX, USBRX);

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

int main( void ) {

    pc.baud(115200);
    vRtcInit();

    xLcdQueue = xQueueCreate( 5, sizeof( struct lcd_msg ) );
    xTempQueue = xQueueCreate( 1, sizeof( int ) );
    xConsoleQueue = xQueueCreate( 1, sizeof( float ) );
    xMmMutex = xSemaphoreCreateMutex();
    xThMutex = xSemaphoreCreateMutex();
    xI2cMutex = xSemaphoreCreateMutex();
    xAlarmSem = xSemaphoreCreateBinary();
    xBlSem = xSemaphoreCreateBinary();
    xHbSem = xSemaphoreCreateBinary();
    xButtonSem = xSemaphoreCreateBinary();

    xTaskCreate( vTask1, "Task 1", 2*configMINIMAL_STACK_SIZE, NULL, 1, NULL );
    xTaskCreate( vTaskTemp, "Temp", 2*configMINIMAL_STACK_SIZE, NULL, 2, NULL );
    xTaskCreate( vTaskLcd, "LCD", 4*configMINIMAL_STACK_SIZE, NULL, 3, NULL );
    xTaskCreate( vTaskSound, "Sound", 2*configMINIMAL_STACK_SIZE, NULL, 2, NULL );
    xTaskCreate( vTaskBubble, "Bubble", 2*configMINIMAL_STACK_SIZE, NULL, 2, NULL );
    xTaskCreate( vTaskHitBit, "HitBit", 2*configMINIMAL_STACK_SIZE, NULL, 2, NULL );
    
    vTaskStartScheduler();

    for( ;; );
    return 0;
}
