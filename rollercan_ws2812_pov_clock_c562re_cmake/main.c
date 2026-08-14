/**
 ******************************************************************************
 * file           : main.c
 * brief          : Main program body
 *                  Calls target system initialization then loop in main.
 ******************************************************************************
 *
 * Copyright (c) 2025 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* Includes ------------------------------------------------------------------*/

#include "main.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ds3231_for_stm32_hal.h"
#include "rollercan.h"
#include "stm32c5xx_hal_tim.h"

/* Private typedef -----------------------------------------------------------*/

/* Private define ------------------------------------------------------------*/

// #define SET_RTC
#define CLOCK_READ_PERIOD 500 // includes colon blinking - a lazy solution :)

#define KNOB_CAN_ID TRIPOD_LEG_C_CAN_ID

#define WS2812_LOGIC_0_CCR 1440 / 24 // PWM clock at 144 MHz
#define WS2812_LOGIC_1_CCR 1440 / 12
#define NUMBER_OF_LEDS 8
#define LED_BUFFER_SIZE (3 * NUMBER_OF_LEDS + 8)

// GRB vs. RGB
#define GREEN_IDX 0
#define RED_IDX 1
#define BLUE_IDX 2

// There are 8 leds and with letters 5x7 one can start from LED number 0 or 1:
#define LED_OFFSET 1

#define DRIVE_READ_PERIOD 400 // ms

#define CLOCK_MESSAGE_SIZE 12 // 00:00:00 MON (12 characters)

/* Private macro -------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

uint8_t rtc_hour;
uint8_t rtc_minute;
uint8_t rtc_second;
uint8_t rtc_day_of_week_id;
uint8_t rtc_day;
uint8_t rtc_month;
uint16_t rtc_year;
uint32_t ClockReadSoftTimer;

hal_tim_handle_t *ws2812_tim;
hal_tim_handle_t *delay_us_tim;
hal_tim_handle_t *delay_100us_tim; // instead of HAL_GetTick() due to interrupts
uint8_t ws2812_data[LED_BUFFER_SIZE];
uint8_t ws2812_ccr[8 * LED_BUFFER_SIZE]; // 64 * 1.25 us reset code
float motor_position;
float motor_speed;
float motor_current;
float motor_temperature;
uint8_t b1_pressed_flag = 0;
uint8_t b1_toggle_variable = 0;
uint32_t DriveReadSoftTimer;
uint8_t colon_blink = 0;

volatile uint16_t ws2812_transfer_complete_flag = 0;

// create all clock glyphs
const uint8_t clock_glyphs[33][8] = {
    // 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, :, space,
    // MON, TUE, WED, THU, FRI, SAT, SUN
    {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110, 0b00000},
    {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110, 0b00000},
    {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111, 0b00000},
    {0b11111, 0b00010, 0b00100, 0b00010, 0b00001, 0b10001, 0b01110, 0b00000},
    {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010, 0b00000},
    {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110, 0b00000},
    {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110, 0b00000},
    {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000, 0b00000},
    {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110, 0b00000},
    {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100, 0b00000},
    {0b00000, 0b01100, 0b01100, 0b00000, 0b01100, 0b01100, 0b00000, 0b00000},
    {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000},
    {0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001,
     0b00000} /* M */,
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110,
     0b00000} /* O */,
    {0b10001, 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001,
     0b00000} /* N */,
    {0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111,
     0b00000} /* T */,
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001,
     0b00000} /* U */,
    {0b1111, 0b00001, 0b00001, 0b01111, 0b00001, 0b00001, 0b11111,
     0b00000} /* E */,
    {0b01010, 0b10101, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001,
     0b00000} /* W */,
    {0b1111, 0b00001, 0b00001, 0b01111, 0b00001, 0b00001, 0b11111,
     0b00000} /* E */,
    {0b00111, 0b01001, 0b10001, 0b10001, 0b10001, 0b01001, 0b00111,
     0b00000} /* D */,
    {0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111,
     0b00000} /* T */,
    {0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001,
     0b00000} /* H */,
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001,
     0b00000} /* U */,
    {0b00001, 0b00001, 0b00001, 0b01111, 0b00001, 0b00001, 0b11111,
     0b00000} /* F */,
    {0b10001, 0b01001, 0b00101, 0b01111, 0b10001, 0b10001, 0b01111,
     0b00000} /* R */,
    {0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110,
     0b00000} /* I */,
    {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110,
     0b00000} /* S */,
    {0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001, 0b01110,
     0b00000} /* A */,
    {0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111,
     0b00000} /* T */,
    {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110,
     0b00000} /* S */,
    {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001,
     0b00000} /* U */,
    {0b10001, 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001,
     0b00000} /* N */};

const uint8_t char_colors[CLOCK_MESSAGE_SIZE] = { // 00:00:00 MON
    GREEN_IDX, GREEN_IDX, RED_IDX,  GREEN_IDX, GREEN_IDX, RED_IDX,
    GREEN_IDX, GREEN_IDX, BLUE_IDX, BLUE_IDX,  BLUE_IDX,  BLUE_IDX};

uint8_t clock_message[CLOCK_MESSAGE_SIZE] = {
    0, 0, /* colon */ 10, 0, 0, /* colon */ 10, 0, 0, /* space */ 11, 0, 1, 2};

/* Private functions prototype -----------------------------------------------*/

void prepare_ws2812_packet(uint8_t *_data, uint8_t *_ccr, uint8_t _num_of_leds);
void clear_all_ws2812(void);
void delay_us(uint32_t _delay);
void show_pov_message(void);
uint32_t BU_GetTick(void);

/**
 * brief:  The application entry point.
 * retval: none but we specify int to comply with C99 standard
 */
int main(void) {
  /** System Init: this code placed in targets folder initializes your system.
   * It calls the initialization (and sets the initial configuration) of the
   * peripherals. You can use STM32CubeMX to generate and call this code or not
   * in this project. It also contains the HAL initialization and the initial
   * clock configuration.
   */
  if (mx_system_init() != SYSTEM_OK) {
    return (-1);
  } else {
    /*
     * You can start your application code here
     */

    DS3231_Init(mx_i2c2_i2c_gethandle());

#ifdef SET_RTC
    GetCompilationTime(&rtc_hour, &rtc_minute, &rtc_second);
    DS3231_SetFullTime(rtc_hour, rtc_minute, rtc_second);
#endif

    rollercan_can_config();
    enable_operation(KNOB_CAN_ID);
    set_speed_mode(KNOB_CAN_ID);
    set_motor_speed(KNOB_CAN_ID, 600);

    ws2812_tim = mx_tim16_gethandle();
    HAL_TIM_Start(ws2812_tim);

    delay_us_tim = mx_tim17_gethandle();
    HAL_TIM_Start(delay_us_tim);

    delay_100us_tim =
        mx_tim5_gethandle(); // instead of HAL_GetTick() due to interrupts
    HAL_TIM_Start(delay_100us_tim);

    DriveReadSoftTimer = BU_GetTick();
    ClockReadSoftTimer = BU_GetTick();

    start_motor(KNOB_CAN_ID);

    while (1) {

      if (BU_GetTick() - ClockReadSoftTimer > CLOCK_READ_PERIOD) {
        ClockReadSoftTimer = BU_GetTick();
        colon_blink ^= 1U;
        rtc_hour = DS3231_GetHour();
        clock_message[7] = rtc_hour / 10U;
        clock_message[6] = rtc_hour % 10U;
        rtc_minute = DS3231_GetMinute();
        clock_message[4] = rtc_minute / 10U;
        clock_message[3] = rtc_minute % 10U;
        rtc_second = DS3231_GetSecond();
        clock_message[1] = rtc_second / 10U;
        clock_message[0] = rtc_second % 10U;
        if (colon_blink == 1) {
          clock_message[5] = 11; // space
          clock_message[2] = 11;
        } else {
          clock_message[5] = 10; // colon
          clock_message[2] = 10;
        }
        rtc_day = DS3231_GetDate();
        rtc_month = DS3231_GetMonth();
        rtc_year = DS3231_GetYear();
        rtc_day_of_week_id = DS3231_GetDayOfWeek() - 1;
        // rtc_day_of_week_id = 6; // testing: 0 (MON) to 6 (SUN)
        clock_message[8] = 11; // space
        clock_message[9] = 12 + (3 * rtc_day_of_week_id);
        clock_message[10] = 12 + (3 * rtc_day_of_week_id) + 1;
        clock_message[11] = 12 + (3 * rtc_day_of_week_id) + 2;
      }

      if (b1_pressed_flag == 1) {
        b1_pressed_flag = 0;
        b1_toggle_variable ^= 1U;
        if (b1_toggle_variable == 1) {
          stop_motor(KNOB_CAN_ID);
        } else {
          start_motor(KNOB_CAN_ID);
        }
      }

      if (BU_GetTick() - DriveReadSoftTimer >
          DRIVE_READ_PERIOD) { // just for inquisitive/curious ones :)
        DriveReadSoftTimer = BU_GetTick();
        motor_position = get_motor_position(KNOB_CAN_ID);
        motor_speed = get_motor_speed(KNOB_CAN_ID);
        motor_current /* mA */ = get_motor_current(KNOB_CAN_ID);
        motor_temperature = get_motor_temperature(KNOB_CAN_ID);
      }

    } /* end while(1)*/
  }
} /* end main */

void prepare_ws2812_packet(uint8_t *_data, uint8_t *_ccr,
                           uint8_t _num_of_leds) {
  for (uint16_t i = 0; i < (8 * 3 * _num_of_leds); i++) {
    _ccr[i] = ((((_data[i / 8]) >> (i % 8)) && 0x01) == 0 ? WS2812_LOGIC_0_CCR
                                                          : WS2812_LOGIC_1_CCR);
  }
  // reset code >= 50 us
  for (uint16_t i = 8 * 3 * _num_of_leds; i < (8 * (3 * _num_of_leds + 8));
       i++) {
    _ccr[i] = 0;
  }
}

void clear_all_ws2812(void) { memset(ws2812_data, 0x00, LED_BUFFER_SIZE); }

void delay_us(uint32_t _delay) {
  uint32_t _start = HAL_TIM_GetCounter(delay_us_tim);
  while (HAL_TIM_GetCounter(delay_us_tim) - _start < _delay) {
    __NOP();
  }
}

void show_pov_message(void) {
  for (uint8_t k = 0; k < CLOCK_MESSAGE_SIZE; k++) { // 00:00:00
    for (uint8_t j = 0; j < 7;
         j++) { // 7-5 gives additional spacing between characters
      for (uint8_t i = 0; i < 8 - LED_OFFSET; i++) {
        ws2812_data[3 * (i + LED_OFFSET) + char_colors[k]] =
            0xFF * (clock_glyphs[clock_message[k]][i] & (1U << j));
      }
      prepare_ws2812_packet(ws2812_data, ws2812_ccr, NUMBER_OF_LEDS);
      HAL_TIM_OC_StartChannel_DMA(ws2812_tim, HAL_TIM_CHANNEL_1, ws2812_ccr,
                                  8 * LED_BUFFER_SIZE);
      while (ws2812_transfer_complete_flag ==
             0) { // interrupt within interrupt -> set lower priority to EXTI10
        __NOP();
      }
      ws2812_transfer_complete_flag = 0;
      delay_us(80);
      clear_all_ws2812();
      prepare_ws2812_packet(ws2812_data, ws2812_ccr, NUMBER_OF_LEDS);
      HAL_TIM_OC_StartChannel_DMA(ws2812_tim, HAL_TIM_CHANNEL_1, ws2812_ccr,
                                  8 * LED_BUFFER_SIZE);
      while (ws2812_transfer_complete_flag == 0) {
        __NOP();
      }
      ws2812_transfer_complete_flag = 0;
      delay_us(250); // guessing and checking to get visually attractive spacing
    }
  }
}

uint32_t BU_GetTick(void) {
  return (HAL_TIM_GetCounter(delay_100us_tim) / 10U);
}

void GetCompilationTime(uint8_t *_hour, uint8_t *_minute, uint8_t *_second) {
  char time_str[] = __TIME__;
  *_second = atoi(time_str + 6);
  *(time_str + 5) = 0;
  *_minute = atoi(time_str + 3);
  *(time_str + 2) = 0;
  *_hour = atoi(time_str);
}

void HAL_EXTI_TriggerCallback(hal_exti_handle_t *hexti,
                              hal_exti_trigger_t trigger) {
  if ((hexti->line == HAL_EXTI_LINE_10) &&
      (trigger == HAL_EXTI_TRIGGER_RISING)) {
    show_pov_message();
  }
  if ((hexti->line == HAL_EXTI_LINE_13) &&
      (trigger == HAL_EXTI_TRIGGER_RISING)) {
    b1_pressed_flag = 1;
  }
}

void HAL_TIM_CompareMatchCallback(hal_tim_handle_t *htim,
                                  hal_tim_channel_t channel) {
  if ((htim->instance == HAL_TIM16) && (channel == HAL_TIM_CHANNEL_1)) {
    ws2812_transfer_complete_flag = 1;
  }
}
