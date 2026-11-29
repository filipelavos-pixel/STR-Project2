//#ifdef notdef

/***************************************************************************
| File: comando.c  -  Concretizacao de comandos (exemplo)
|
| Autor: Carlos Almeida (IST)
| Data:  Nov 2002
***************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "mbed.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "temp.h"
#include "sound.h"
#include "rtc.h"
#include "bubble.h"
#include "hitbit.h"

/*-------------------------------------------------------------------------+
| Function: cmd_sair - termina a aplicacao
+--------------------------------------------------------------------------*/ 
void cmd_sair (int argc, char **argv)
{
//  exit(0);
}

/*-------------------------------------------------------------------------+
| Function: cmd_test - apenas como exemplo
+--------------------------------------------------------------------------*/ 
void cmd_test (int argc, char** argv)
{
  int i;

  /* exemplo -- escreve argumentos */
  for (i=0; i<argc; i++)
    printf ("argv[%d] = %s\n", i, argv[i]);
}

/* Read date and time from RTC (dd/MM/YYYY hh:mm:ss) */
void cmd_rdt (int argc, char** argv)
{
  time_t t;
  struct tm tm_current;
  char buf[20];

  t = time(NULL);
  localtime_r(&t, &tm_current);
  strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", &tm_current);
  printf("%s\n", buf);
}

/* Read clock time from RTC (hh:mm:ss) */
void cmd_rc (int argc, char** argv)
{
  time_t t;
  struct tm tm_current;
  char buf[9];

  t = time(NULL);
  localtime_r(&t, &tm_current);
  strftime(buf, sizeof(buf), "%H:%M:%S", &tm_current);
  printf("%s\n", buf);
}

/* Set clock time on RTC, keeping the current date */
void cmd_sc (int argc, char** argv)
{
  time_t t;
  struct tm tm_current;
  int h, m, s;

  if (argc != 4) {
    printf("wrong number of arguments\n");
    return;
  }

  h = atoi(argv[1]);
  m = atoi(argv[2]);
  s = atoi(argv[3]);

  if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) {
    printf("argument out of bounds (h 0-23, m 0-59, s 0-59)\n");
    return;
  }

  t = time(NULL);
  localtime_r(&t, &tm_current);
  tm_current.tm_hour = h;
  tm_current.tm_min = m;
  tm_current.tm_sec = s;
  t = mktime(&tm_current);
  set_time(t);
}

/* Set date on RTC, keeping the current time */
void cmd_sd (int argc, char** argv)
{
  time_t t;
  struct tm tm_current;
  int day, month, year;

  if (argc != 4) {
    printf("wrong number of arguments\n");
    return;
  }

  day = atoi(argv[1]);
  month = atoi(argv[2]);
  year = atoi(argv[3]);

  if (day < 1 || day > 31 || month < 1 || month > 12 || year < 1970 || year > 2037) {
    printf("argument out of bounds (d 1-31, M 1-12, Y 1970-2037)\n");
    return;
  }

  t = time(NULL);
  localtime_r(&t, &tm_current);
  tm_current.tm_mday = day;
  tm_current.tm_mon = month - 1;
  tm_current.tm_year = year - 1900;
  t = mktime(&tm_current);

  if (t == (time_t)-1 || tm_current.tm_mday != day || tm_current.tm_mon != month - 1) {
    printf("invalid date\n");
    return;
  }

  set_time(t);
}

/* Read temperature from temperature task */
void cmd_rt (int argc, char** argv)
{
  int v_n = 0;
  float temp;

  xQueueSend(xTempQueue, &v_n, 0);
  if (xQueueReceive(xConsoleQueue, &temp, 1000) == pdTRUE) {
    printf("\n%.1f\n", temp);
  } else {
    printf("no answer\n");
  }
}

/* Read max and min temperature records */
void cmd_rmm (int argc, char** argv)
{
  float max, min;
  time_t max_t, min_t;
  struct tm current_tm;
  char buf[20];

  xSemaphoreTake(xMmMutex, portMAX_DELAY);
  max = tmax;
  min = tmin;
  max_t = tmax_t;
  min_t = tmin_t;
  xSemaphoreGive(xMmMutex);

  if (max < min) {
    printf("\nno records\n");
    return;
  }

  localtime_r(&max_t, &current_tm);
  strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", &current_tm);
  printf("\nmax: %.1f ºC %s\n", max, buf);

  localtime_r(&min_t, &current_tm);
  strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", &current_tm);
  printf("min: %.1f ºC %s\n", min, buf);
}

/* Clear max and min temperature records */
void cmd_cmm (int argc, char** argv)
{
  xSemaphoreTake(xMmMutex, portMAX_DELAY);
  tmax = -1000;
  tmin = 1000;
  xSemaphoreGive(xMmMutex);
}

/* Read parameters pmon and tala */
void cmd_rp (int argc, char** argv)
{
  printf("\npmon = %d s\ntala = %d s\n", pmon, tala);
}

/* Modify monitoring period (0 disables it) */
void cmd_mmp (int argc, char** argv)
{
  int p;
  int v_n = -1;

  if (argc != 2) {
    printf("wrong number of arguments\n");
    return;
  }

  p = atoi(argv[1]);

  if (p < 0 || p > 99) {
    printf("argument out of bounds (0-99)\n");
    return;
  }

  pmon = p;
  xQueueSend(xTempQueue, &v_n, 0);
}

/* Modify alarm duration */
void cmd_mta (int argc, char** argv)
{
  int t;

  if (argc != 2) {
    printf("wrong number of arguments\n");
    return;
  }

  t = atoi(argv[1]);

  if (t < 0 || t > 60) {
    printf("argument out of bounds (0-60)\n");
    return;
  }

  tala = t;
}

/* Set temperature alarm thresholds */
void cmd_sat (int argc, char** argv)
{
  int tl, th;

  if (argc != 3) {
    printf("wrong number of arguments\n");
    return;
  }

  tl = atoi(argv[1]);
  th = atoi(argv[2]);

  if (tl < 0 || tl > 50 || th < 0 || th > 50) {
    printf("argument out of bounds (tl 0-50, th 0-50)\n");
    return;
  }

  if (tl > th) {
    printf("tl must not be greater than th\n");
    return;
  }

  xSemaphoreTake(xThMutex, portMAX_DELAY);
  tlow = tl;
  thigh = th;
  xSemaphoreGive(xThMutex);
}

/* Activate or deactivate temperature alarm */
void cmd_adat (int argc, char** argv)
{
  int v;

  if (argc != 2) {
    printf("wrong number of arguments\n");
    return;
  }

  v = atoi(argv[1]);

  if (v != 0 && v != 1) {
    printf("argument out of bounds (0-1)\n");
    return;
  }

  alat = v;
}

/* Activate or deactivate config sound */
void cmd_adcs (int argc, char** argv)
{
  int v;

  if (argc != 2) {
    printf("wrong number of arguments\n");
    return;
  }

  v = atoi(argv[1]);

  if (v != 0 && v != 1) {
    printf("argument out of bounds (0-1)\n");
    return;
  }

  cs = v;
}

/* Set alarm clock time (hours, minutes, seconds) */
void cmd_sac (int argc, char** argv)
{
  int h, m, s;

  if (argc != 4) {
    printf("wrong number of arguments\n");
    return;
  }

  h = atoi(argv[1]);
  m = atoi(argv[2]);
  s = atoi(argv[3]);

  if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) {
    printf("argument out of bounds (h 0-23, m 0-59, s 0-59)\n");
    return;
  }

  LPC_RTC->AMR = 0xFF;
  LPC_RTC->ALHOUR = h;
  LPC_RTC->ALMIN = m;
  LPC_RTC->ALSEC = s;
  LPC_RTC->AMR = 0xF8;
}

/* Activate or deactivate alarm clock */
void cmd_adac (int argc, char** argv)
{
  int v;

  if (argc != 2) {
    printf("wrong number of arguments\n");
    return;
  }

  v = atoi(argv[1]);

  if (v != 0 && v != 1) {
    printf("argument out of bounds (0-1)\n");
    return;
  }

  alac = v;
}

/* Read alarm clock and temperature alarm info */
void cmd_rai (int argc, char** argv)
{
  int h, m, s;
  int tl, th;
  char ac[10], at[10];

  h = LPC_RTC->ALHOUR;
  m = LPC_RTC->ALMIN;
  s = LPC_RTC->ALSEC;

  xSemaphoreTake(xThMutex, portMAX_DELAY);
  tl = tlow;
  th = thigh;
  xSemaphoreGive(xThMutex);

  if (alac == 1) {
    strcpy(ac, "active");
  } else {
    strcpy(ac, "inactive");
  }

  if (alat == 1) {
    strcpy(at, "active");
  } else {
    strcpy(at, "inactive");
  }

  printf("\nalarm clock = %02d:%02d:%02d\n", h, m, s);
  printf("ac = %s\n", ac);
  printf("tlow = %d ºC\nthigh = %d ºC\n", tl, th);
  printf("at = %s\n", at);
}

/* Activate or deactivate bubble level */
void cmd_adbl (int argc, char** argv)
{
  int v, old;

  if (argc != 2) {
    printf("wrong number of arguments\n");
    return;
  }

  v = atoi(argv[1]);

  if (v != 0 && v != 1) {
    printf("argument out of bounds (0-1)\n");
    return;
  }

  old = bl;
  bl = v;

  if (old == 0 && v == 1) {
    xSemaphoreGive(xBlSem);
  }
}

/* Activate or deactivate hit bit game */
void cmd_adhb (int argc, char** argv)
{
  int v, old;

  if (argc != 2) {
    printf("wrong number of arguments\n");
    return;
  }

  v = atoi(argv[1]);

  if (v != 0 && v != 1) {
    printf("argument out of bounds (0-1)\n");
    return;
  }

  old = hb;
  hb = v;

  if (old == 0 && v == 1) {
    xSemaphoreGive(xHbSem);
  }
}

/* Read task state (bubble level, hit bit, config sound) */
void cmd_rts (int argc, char** argv)
{
  char state_bl[10], state_hb[10], state_cs[10];

  if (bl == 1) {
    strcpy(state_bl, "active");
  } else {
    strcpy(state_bl, "inactive");
  }

  if (hb == 1) {
    strcpy(state_hb, "active");
  } else {
    strcpy(state_hb, "inactive");
  }

  if (cs == 1) {
    strcpy(state_cs, "active");
  } else {
    strcpy(state_cs, "inactive");
  }

  printf("\nbl = %s\n", state_bl);
  printf("hb = %s\n", state_hb);
  printf("cs = %s\n", state_cs);
}

//#endif //notdef