
#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"

#include "serial.h"
#include "Delay.h"
#include "SysTick.h"
#include "Dht11.h"
#include "OLED.h"
#include "Relay.h"

#include <stdio.h>
#include <stdint.h>


#define MODE_OFF        0
#define MODE_SINGLE     1
#define MODE_WATERFALL  2


#define LED_ALL (GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5 | \
                 GPIO_Pin_6 | GPIO_Pin_7)

int main(void)
{
    
    DHT11_Data_TypeDef myDHT11Data;

    uint8_t res = 0;
    uint8_t cmd = 0;

    
    char send_buffer[50];

    
    char oled_buffer[20];

    
    uint32_t last_read_time = 0;
    uint32_t last_print_time = 0;
    uint32_t last_water_time = 0;

    
    uint32_t water_step = 0;
    uint8_t work_mode = MODE_OFF;

    
    uint8_t relay_state = 0;

    GPIO_InitTypeDef GPIO_InitStructure;

   

    Delay_Init();
    SysTick_Init();

    Serial_Init();
    DHT11_GPIO_Config();

    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = LED_ALL;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_Init(GPIOA, &GPIO_InitStructure);

    
    GPIO_SetBits(GPIOA, LED_ALL);

    
    OLED_Init();

   
    Relay_Init();

    
    Relay_OFF();

 

    OLED_ShowString(1, 1, "IoT NODE START");

    OLED_ShowString(2, 1, "Temp: --.- C");

    OLED_ShowString(3, 1, "Humi: --.- %");

    OLED_ShowString(4, 1, "Relay: OFF");

    Serial_SendString("IoT Node Start!\r\n");

  

    while (1)
    {
       
          

        if (Get_Tick() - last_read_time >= 2000)
        {
            last_read_time = Get_Tick();

            res = Read_DHT11(&myDHT11Data);

            if (res == 1)
            {
                
                sprintf(oled_buffer,
                        "Temp: %3d.%d C   ",
                        myDHT11Data.temp_int,
                        myDHT11Data.temp_deci);

                OLED_ShowString(2, 1, oled_buffer);

                
                sprintf(oled_buffer,
                        "Humi: %3d.%d %%   ",
                        myDHT11Data.humi_int,
                        myDHT11Data.humi_deci);

                OLED_ShowString(3, 1, oled_buffer);
            }
            else
            {
                OLED_ShowString(2, 1, "Temp: Read Error");
                OLED_ShowString(3, 1, "Humi: Read Error");
            }
        }

    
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

    

        if (Serial_GetRxFlag() == 1)
        {
            cmd = Serial_GetRxData();

           
            if (cmd == '0')
            {
                work_mode = MODE_OFF;

                GPIO_SetBits(GPIOA, LED_ALL);

                OLED_ShowString(4, 1,
                                relay_state ? "Relay: ON " :
                                              "Relay: OFF");
            }

           
            else if (cmd == '1')
            {
                work_mode = MODE_SINGLE;

                GPIO_SetBits(GPIOA, LED_ALL);

                GPIO_ResetBits(GPIOA, GPIO_Pin_1);
            }

           
            else if (cmd == '2')
            {
                work_mode = MODE_WATERFALL;

                water_step = 0;

                last_water_time = Get_Tick();
            }

           
            else if (cmd == '3')
            {
                Relay_ON();

                relay_state = 1;

                OLED_ShowString(4, 1, "Relay: ON ");
            }

           
            else if (cmd == '4')
            {
                Relay_OFF();

                relay_state = 0;

                OLED_ShowString(4, 1, "Relay: OFF");
            }
        }

       
        if (work_mode == MODE_WATERFALL)
        {
            if (Get_Tick() - last_water_time >= 500)
            {
                last_water_time = Get_Tick();

               
                GPIO_SetBits(GPIOA, LED_ALL);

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
