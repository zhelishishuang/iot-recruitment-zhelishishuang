
#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"
#include "serial.h"
#include "Delay.h"
#include "SysTick.h"
#include "Dht11.h"
#include "OLED.h"       // OLED??
#include <stdio.h>

#define MODE_OFF 0
#define MODE_SINGLE 1
#define MODE_WATERFALL 2

int main(void)
{
    // =========================================================
    // 1. ????
    // =========================================================
    DHT11_Data_TypeDef myDHT11Data;
    uint8_t res = 1;
    char send_buffer[50];
    uint8_t cmd = 0;

    uint32_t last_read_time = 0;
    uint32_t last_print_time = 0;

    // ???????
    uint32_t last_water_time = 0;
    uint32_t water_step = 0;
    uint8_t work_mode = MODE_OFF;

    GPIO_InitTypeDef GPIO_InitStructure;

    // =========================================================
    // 2. ?????
    // =========================================================
    Delay_Init();
    SysTick_Init();
    Serial_Init();
    DHT11_GPIO_Config();

    // ???LED??
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_4 |
                                  GPIO_Pin_5 | GPIO_Pin_6 |
                                  GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_4 |
                        GPIO_Pin_5 | GPIO_Pin_6 |
                        GPIO_Pin_7);

    // =========================================================
    // 3. OLED????????
    // =========================================================
    OLED_Init();

    OLED_ShowString(1, 1, "OLED TEST");
    OLED_ShowString(2, 1, "STM32F103");
    OLED_ShowString(3, 1, "HELLO WORLD");

   

    // =========================================================
    // 4. ????
    // =========================================================
    Serial_SendString("Hello World\r\n");
    Delay_ms(1000);

    // =========================================================
    // 5. ???
    // =========================================================
    while (1)
    {
        // -----------------------------------------------------
        // A. ?2?????DHT11
        // -----------------------------------------------------
        if (Get_Tick() - last_read_time >= 2000)
        {
            last_read_time = Get_Tick();

            res = Read_DHT11(&myDHT11Data);
        }

        // -----------------------------------------------------
        // B. ?5??????????
        // -----------------------------------------------------
        if (Get_Tick() - last_print_time >= 5000)
        {
            last_print_time = Get_Tick();

            if (res == 1)
            {
                sprintf(send_buffer,
                        "Success: T:%d.%d C, H:%d.%d %%\r\n",
                        myDHT11Data.temp_int,
                        myDHT11Data.temp_deci,
                        myDHT11Data.humi_int,
                        myDHT11Data.humi_deci);
            }
            else
            {
                sprintf(send_buffer, "Read Failed\r\n");
            }

            Serial_SendString(send_buffer);
        }

        // -----------------------------------------------------
        // C. ??ESP32???????
        // -----------------------------------------------------
        if (Serial_GetRxFlag() == 1)
        {
            cmd = Serial_GetRxData();

            if (cmd == '1')
            {
                work_mode = MODE_SINGLE;

                GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_4 |
                                    GPIO_Pin_5 | GPIO_Pin_6 |
                                    GPIO_Pin_7);

                GPIO_ResetBits(GPIOA, GPIO_Pin_1);
            }
            else if (cmd == '0')
            {
                work_mode = MODE_OFF;

                GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_4 |
                                    GPIO_Pin_5 | GPIO_Pin_6 |
                                    GPIO_Pin_7);
            }
            else if (cmd == '2')
            {
                work_mode = MODE_WATERFALL;
                water_step = 0;
                last_water_time = Get_Tick();
            }
        }

        // -----------------------------------------------------
        // D. ????????
        // -----------------------------------------------------
        if (work_mode == MODE_WATERFALL)
        {
            if (Get_Tick() - last_water_time >= 500)
            {
                last_water_time = Get_Tick();

                GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_4 |
                                    GPIO_Pin_5 | GPIO_Pin_6 |
                                    GPIO_Pin_7);

                switch (water_step)
                {
                    case 0:
                        GPIO_ResetBits(GPIOA, GPIO_Pin_1);
                        break;

                    case 1:
                        GPIO_ResetBits(GPIOA, GPIO_Pin_4);
                        break;

                    case 2:
                        GPIO_ResetBits(GPIOA, GPIO_Pin_5);
                        break;

                    case 3:
                        GPIO_ResetBits(GPIOA, GPIO_Pin_6);
                        break;

                    case 4:
                        GPIO_ResetBits(GPIOA, GPIO_Pin_7);
                        break;
                }

                water_step++;

                if (water_step >= 5)
                {
                    water_step = 0;
                }
            }
        }
    }
}
