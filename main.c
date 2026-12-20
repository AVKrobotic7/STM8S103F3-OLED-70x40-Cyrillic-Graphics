/* MAIN.C file
 * 
 * Copyright (c) 2002-2005 STMicroelectronics
 */

#include "STM8S.h"
#include "SSD1306.h"
#include "stm8s_delay.h"
//OLED SSd1306 70X40
unsigned char buffer[buffer_size];
// Створюємо масив індексів для імені Олексій
const unsigned char name_oleksiy[] = {24, 46, 14, 20, 12, 18, 44};

 // 1. Оголошення змінних (Тільки тут!)
 uint8_t col = 0;
 volatile uint16_t i=0;
#define WHITE  1  // Означає, що піксель світиться (для монохромних OLED/LCD)
#define BLACK  0  // Означає, що піксель вимкнено
 

  char count_str[3]; // Масив на 3 символи: для цифр та нуль-термінатора
 /* 1. Оголошення ВСІХ змінних спочатку */
	char keys; 
  char str[2]; 
	uint16_t val; // Глобальна або локальна змінна
//строка переменных до 20 символов
  char display_buf[21]; // Буфер для тексту (20 символів + термінатор)
  uint8_t pos = 0;      // Поточна позиція
//ADC convertion
	char adc_str[6]; // Буфер для тексту (5 цифр + нуль-термінатор)
  uint16_t adc_val;
  uint16_t timeout = 5000;


//Прототипы подпрограмм
void setup_clock(void);
void setup_GPIOs(void);
void Display_Number(int num);
void ADC_Config(void);
uint16_t Read_ADC(void);
void itoa_simple(uint16_t n, char *s);



void main(void)
{
         //ADC_Config();     // Ваша функція конфігурації
				 OLED_init();
				 setup_GPIOs(); // ОБОВ'ЯЗКОВО викликати для роботи клавіатури!
				 
         OLED_clear_buffer();
		     OLED_fill(0x00);
				 //OLED_print_string(15, 1, "Lesha 2026"); 
				 // Викликаємо функцію: координати (x=10, page=2), масив, довжина (7 літер)
				 OLED_print_ua_indices(30, 1, name_oleksiy, 7);
         					
					Draw_Fast_Line(0, 0, 39);      // Ліва межа
					Draw_Fast_Line(70, 0, 39);    // Права межа
					Draw_Line(0, 1, 70, 1, ON);   // Верхня межа
					Draw_Line(0, 28, 70, 28, ON); // Нижня межа
					
					delay_ms(200);
					OLED_fill(0x00);
				
					
				while (1) {
        // 1. Зчитуємо значення
        //adc_val = Read_ADC();
				OLED_fill(0x00);
				Draw_Line(0, 1, 68, 1, ON);   // Верхня межа
				Draw_Line(0, 28, 68, 28, ON); // Нижня межа
				//OLED_fill(0x00);
				Draw_Rectangle(0, 2, 20, 28, YES, WHITE, SQUARE);
				
				//adc_val = 1234; // Тимчасово для тесту
				
				adc_val = Read_ADC();
				// Викликаємо функцію: координати (x=10, page=2), масив, довжина (7 літер)
				//OLED_print_ua_indices(25, 2, name_oleksiy, 7);
        // 2. Перетворюємо число в рядок (наприклад, "00512")
        itoa_simple(adc_val, adc_str);
				
				//Draw_Fast_Line(2, 2, 28);      // Внутрішнє ліво
				//Draw_Fast_Line(123, 2, 28);    // Внутрішнє право
        // 3. Виводимо на екран (координати підберіть під дизайн)
				
        // Наприклад, у центрі під рамкою
       	OLED_print_string(45, 1, adc_str);
        //delay_ms(200); // Пауза, щоб цифри не миготіли занадто швидко
				
				// Наприклад, малюємо заповнений прямокутник від точки (10, 10) 
				// до (18, 30), що дає розмір 8x20
				Draw_Rectangle(50, 2, 68, 28, YES, WHITE, SQUARE);
				//Draw_Rectangle(80, 5, 100, 20, NO, WHITE, SQUARE);
					
					// 2. Блимаємо Port B (пін 4)
       // PB_ODR |= (1 << 4);
        //delay_ms(50);
        //PB_ODR &= ~(1 << 4);
				delay_ms(200);
        }
					
		 
}
//First clock	

//Is not quarz

//Variant 6

void setup_clock(void)
{
    CLK_DeInit();
    
    // Вмикаємо внутрішній генератор (HSI)
    CLK_HSICmd(ENABLE);
    while(CLK_GetFlagStatus(CLK_FLAG_HSIRDY) == FALSE);
    
    // Встановлюємо максимальну швидкість 16 МГц (без подільника)
    CLK_HSIPrescalerConfig(CLK_PRESCALER_HSIDIV1);
    CLK_SYSCLKConfig(CLK_PRESCALER_CPUDIV1);
    
    // Перемикаємо систему на HSI
    CLK_ClockSwitchConfig(CLK_SWITCHMODE_AUTO, CLK_SOURCE_HSI, 
                          DISABLE, CLK_CURRENTCLOCKSTATE_ENABLE);
    
    // Вмикаємо тактування I2C
    CLK_PeripheralClockConfig(CLK_PERIPHERAL_I2C, ENABLE);
    
		 CLK_PeripheralClockConfig(CLK_PERIPHERAL_ADC, ENABLE);
		
    // Вимикаємо все інше для стабільності
    CLK_PeripheralClockConfig(CLK_PERIPHERAL_SPI, DISABLE);
    //CLK_PeripheralClockConfig(CLK_PERIPHERAL_ADC, DISABLE);
    CLK_PeripheralClockConfig(CLK_PERIPHERAL_UART2, DISABLE);
    CLK_PeripheralClockConfig(CLK_PERIPHERAL_TIMER1, DISABLE);
}



// Вмикаємо HSE (зовнішній кварц)


void setup_GPIOs(void)
{

     // Маска для рядків PC2, PC3 (0x0C = 00001100)
    GPIO_Init(GPIOC, (GPIO_Pin_TypeDef)(GPIO_PIN_5 | GPIO_PIN_7), GPIO_MODE_IN_PU_NO_IT);
    
    // Маска для стовпців PC4-PC7 (0xF0 = 11110000)
    
		//GPIO_Init(GPIOC, (GPIO_Pin_TypeDef)(GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7), 
         // GPIO_MODE_OUT_PP_HIGH_FAST);
					
		// ДОДАЄМО: Рядок на Port D (PD2)
    GPIO_Init(GPIOD, (GPIO_Pin_TypeDef)GPIO_PIN_2, GPIO_MODE_IN_PU_NO_IT);			

}

// счетчик цифр
void Display_Number(int num) {
    if (num < 10) {
        count_str[0] = (num % 10) + '0'; // Одиниці
        count_str[1] = '\0';             // Кінець рядка
    } else {
        count_str[0] = (num / 10) + '0'; // Десятки
        count_str[1] = (num % 10) + '0'; // Одиниці
        count_str[2] = '\0';             // Кінець рядка
    }

    OLED_fill(0x00); // Очистити екран
     
    OLED_print_string(60, 1, count_str); // Вивід числа по центру
}
//Формирователь строки букв и цифр вариант 1


//ADC variant 1

//variant 2

void ADC_Config(void) {
    // 1. Тактування (ОК)
    CLK_PeripheralClockConfig(CLK_PERIPHERAL_ADC, ENABLE);
    
    // 2. Ініціалізація
    ADC1_Init(ADC1_CONVERSIONMODE_SINGLE, 
              ADC1_CHANNEL_2, 
              // ПОМИЛКА: FCPU_D2 для 16МГц дасть 8МГц, а ліміт АЦП — 4МГц. 
              // Краще вибрати як мінімум D8 (для 16МГц) або D10.
              ADC1_PRESSEL_FCPU_D8, 
              // ПОМИЛКА: Якщо ви плануєте запускати АЦП вручну кодом,
              // виберіть ADC1_EXTTRIG_GPIO (це стандарт для програмного старту).
              ADC1_EXTTRIG_GPIO, DISABLE, 
              ADC1_ALIGN_RIGHT, 
              // ПОМИЛКА: Ви налаштовуєте ADC1_CHANNEL_2, 
              // тому вимикати тригер Шмітта треба теж для CHANNEL2.
              ADC1_SCHMITTTRIG_CHANNEL2, DISABLE);
    
    // 3. Увімкнення (виводить з Power Down)
    ADC1_Cmd(ENABLE); 
    
    // ПРИМІТКА: Для STM8 перший виклик ADC1_Cmd(ENABLE) лише вмикає живлення.
    // Щоб почати перетворення в режимі SINGLE, потрібно викликати 
    // ADC1_Cmd(ENABLE) або ADC1_StartConversion() ще раз безпосередньо перед зчитуванням.
}



//variant 2
uint16_t Read_ADC(void) {
    // Примусово вмикаємо ще раз (про всяк випадок)
    ADC1_Cmd(ENABLE); 
    
    // Запускаємо
    ADC1_StartConversion(); 
    
    // Додаємо лічильник таймауту, щоб не "вішати" весь МК
    
    while (ADC1_GetFlagStatus(ADC1_FLAG_EOC) == RESET && timeout--) ; 
    
    if (timeout == 0) return 0; // Якщо зависло — повертаємо 0

    return ADC1_GetConversionValue();
}

//Hex to decimal 6 digit вариант 1

void itoa_simple(uint16_t n, char *s) {
    s[0] = (n / 10000) + '0';
    s[1] = ((n / 1000) % 10) + '0';
    s[2] = ((n / 100) % 10) + '0';
    s[3] = ((n / 10) % 10) + '0';
    s[4] = (n % 10) + '0';
    s[5] = '\0';

    // Заміна лівих нулів на пробіли (опціонально)
    for( i = 0; i < 4; i++) {
        if(s[i] == '0') s[i] = ' '; 
        else break;
    }
}

