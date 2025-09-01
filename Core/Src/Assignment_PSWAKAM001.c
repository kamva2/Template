//********************************************************************
//*                EEE2050F Digital Stopwatch                        *
//*              Making a stop watch that laps                       *
//********************************************************************

#include "stm32f0xx.h"
#include <lcd_stm32f0.c>
#include <stdbool.h>
#include "lcd_stm32f0.h"

//============================== CONSTANTS ===============================
// Start
#define SW0 (!(GPIOA->IDR & GPIO_IDR_0))
// Lap
#define SW1 (!(GPIOA->IDR & GPIO_IDR_1))
//Stop
#define SW2 (!(GPIOA->IDR & GPIO_IDR_2))
//Reset
#define SW3 (!(GPIOA->IDR & GPIO_IDR_3))

//============================== GLOBAL VARIABLES =========================
volatile uint8_t hundredths = 0;
volatile uint8_t seconds = 0;
volatile uint8_t minutes = 0;

volatile uint8_t lapHundredths = 0;
volatile uint8_t lapSeconds = 0;
volatile uint8_t lapMinutes = 0;

bool startFlag = false;
bool lapFlag = false;
bool stopFlag = false;
bool resetFlag = true;

//============================== FUNCTION DECLARATIONS ===================
void init_GPIO(void);
void init_TIM14(void);
//void TIM14_IRQHandler(void);
void checkPB(void);
void display(void);
void convert2BCDASCII(const uint8_t min, const uint8_t sec, const uint8_t hund, char *resultPtr);

//============================== MAIN FUNCTION ===========================
int main(void) {
    init_GPIO();
    init_LCD();
    init_TIM14();

    while (1) {
        checkPB();
        display();

        for (volatile uint32_t i = 0; i < 10000; i++); //to deplay the increment and for better LCD display
    }
}

//============================== FUNCTION DEFINITIONS =====================

void init_GPIO(void) {
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN | RCC_AHBENR_GPIOBEN;
    
    // Configure PA0–PA3(buttons) as input 
    GPIOA->MODER &= ~(0b00000011111111);
    GPIOA->PUPDR &= ~(0b00000011111111);
    GPIOA->PUPDR |=  (0b00000001010101);

    // Configure PB0–PB3(LEDs) as output
    GPIOB->MODER &= ~(0b00000011111111);
    GPIOB->MODER |=  (0b00000001010101);
}

void init_TIM14(void) {
    // Enable the clock for TIM14
    RCC->APB1ENR |= RCC_APB1ENR_TIM14EN;
    TIM14->PSC = 2-1; 
    TIM14->ARR = 40000-1;      
    // Enable update interrupt,UIE
    TIM14->DIER |= TIM_DIER_UIE;
    // Start the timer,CEN
    TIM14->CR1 |= TIM_CR1_CEN;
    // Enable TIM14 interrupt in NVIC
    NVIC_EnableIRQ(TIM14_IRQn);
}

void TIM14_IRQHandler(void) {
    // if update interrupt flag is set
    if (TIM14->SR & TIM_SR_UIF) {
        // Clear the bits
        TIM14->SR &= ~TIM_SR_UIF;

        // Only count when running
        if (startFlag && !stopFlag) {
            hundredths++; // update the count
            if (hundredths >= 100) {
                hundredths = 0; //resets after count updated
                seconds++;
                if (seconds >= 60) {
                    seconds = 0;
                    minutes++;
                    if (minutes >= 60) {
                        minutes = 0;
                    }
                }
            }
        }
    }
}

void checkPB(void) {
    // Start
    if (SW0) { 
        startFlag = true;
        stopFlag = false;
        resetFlag = false;
        lapFlag = false;
    }
    // LAP
    else if (SW1) { 
        lapFlag = true;
        startFlag = true;
        stopFlag = false;
        resetFlag = false;

        lapHundredths = hundredths;
        lapMinutes=minutes;
        lapSeconds=seconds;
    }
    //Stop
    else if (SW2) { 
        stopFlag = true;
        lapFlag = false;
        startFlag = true;
        resetFlag = false;
    }
    // RESET
    else if (SW3) { 
        hundredths = 0;
        seconds = 0;
        minutes = 0;
        resetFlag = true;
        startFlag = false;
        stopFlag = false;
        lapFlag = false;
    }
}

void convert2BCDASCII(const uint8_t min, const uint8_t sec, const uint8_t hund, char *resultPtr) {
    // Convert the time to ASCII format
    resultPtr[0] = (min / 10) + '0';
    resultPtr[1] = (min % 10) + '0';
    resultPtr[2] = ':';
    resultPtr[3] = (sec / 10) + '0';
    resultPtr[4] = (sec % 10) + '0';
    resultPtr[5] = '.';
    resultPtr[6] = (hund / 10) + '0';
    resultPtr[7] = (hund % 10) + '0';
    resultPtr[8] = '\0';   // terminating the string
}

void display(void) {
    char timeStr[9];

    if (resetFlag) {
        lcd_command(CLEAR);
        lcd_putstring("Stopwatch");//displaying the message
        lcd_command(0xC0); // move to line 2
        lcd_putstring("Press SW0...");
        GPIOB->ODR = 0b00001000; //set pin4(for LED) high
    }
    else if (startFlag && !lapFlag && !stopFlag) {
        //calling the convert function to convert the lap time to ASCII format
        convert2BCDASCII(minutes, seconds, hundredths, timeStr);
        lcd_command(CLEAR);
        lcd_putstring("Time");
        lcd_command(0xC0);
        lcd_putstring(timeStr);//displaying time
        GPIOB->ODR = 0b00000001; //seting LED1 high
    }
    else if (startFlag && lapFlag) {
        convert2BCDASCII(lapMinutes, lapSeconds, lapHundredths, timeStr);
        lcd_command(CLEAR);
        lcd_putstring("LAP");
        lcd_command(0xC0); 
        lcd_putstring(timeStr);
        GPIOB->ODR = 0b00000010;//setting LED2
        TIM14->CR1 |= TIM_CR1_CEN;
    }
    else if (stopFlag) {
        convert2BCDASCII(minutes, seconds, hundredths, timeStr);
        lcd_command(CLEAR);
        lcd_putstring("STOPPED");//displaying the message
        lcd_command(0xC0); 
        lcd_putstring(timeStr);// displaying the time
        GPIOB->ODR = 0b00000100;//settng  LED3
    }
}
