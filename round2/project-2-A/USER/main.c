#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"
#include "serial.h"      // ´®¿ÚÍ¨ÐÅ
#include "Delay.h"       //DWTÎ¢ÃëÑÓ³Ù
#include "SysTick.h"     //Ê±¼ä´Á
#include "Dht11.h"       //
#include <stdio.h>   // sprintf

#define MODE_OFF 0
#define MODE_SINGLE 1
#define MODE_WATERFALL 2 //¶¨ÒåÈýÖÖÄ£Ê½

int main(void)
{
	  
    // =========================================================
    // 1.ÔÚÖ´ÐÐÓï¾äÖ®Ç°ÉêÃ÷±äÁ¿
    // =========================================================
    DHT11_Data_TypeDef myDHT11Data; 
    uint8_t res = 1;                // 1´ú±íÊ§°Ü 0´ú±í³É¹¦
    char send_buffer[50];   
    uint8_t cmd = 0;	

    uint32_t last_read_time = 0;    //¼ÇÂ¼ÉÏÒ»´Î¶Á´«¸ÐÆ÷µÄÊ±¼ä´Á
    uint32_t last_print_time = 0;   //¼ÇÂ¼ÉÏÒ»´Î´òÓ¡Êý¾ÝµÄÊ±¼ä´Á
	
	  //Á÷Ë®µÆ¿ØÖÆ±äÁ¿
	  uint32_t last_water_time = 0;
	  uint32_t water_step = 0;
	  uint8_t work_mode = MODE_OFF; //¿ª»úÄ¬ÈÏÈ«Ãð
    GPIO_InitTypeDef GPIO_InitStructure;
    // =========================================================
    // 2.Ó²¼þ³õÊ¼»¯
    // =========================================================
    Delay_Init();        // ³õÊ¼»¯DWT£¨DHT11ÄÚ²¿µÄÎ¢ÃëµÈ´ý£©
    SysTick_Init();      // SysTick,Æô¶¯1msÃë±í£¨¸øGet-tickÓÃ£©
  	Serial_Init();       // ³õÊ¼»¯´®¿Ú£¨ºÍesp32Í¨ÐÅ+´òÓ¡sprinf£©
    DHT11_GPIO_Config(); // ³õÊ¼»¯DHT11Òý½Å(PA0)

    //³õÊ¼»¯¿ØÖÆµÆµÄÒý½Å
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 
    | GPIO_Pin_7;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
		
    GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 
    | GPIO_Pin_7); //¸ßµçÆ½Êä³ö

    Serial_SendString("Hello World\r\n");
    Delay_ms(1000); 
		// =========================================================
    // 3.·Ç×èÈûÑ­»·
    // =========================================================
    while (1)
    {
        // -----------------------------------------------------
//A:Ã¿Á½Ãë¶ÁÈ¡Ò»´ÎDHT11
        // -----------------------------------------------------
        //ÀûÓÃÎÞ·ûºÅÕûÊý¼õ·¨£¡£¡£¡¿ÉÒÔ±ÜÃâ¼ÆÊýÆ÷Òç³ö
        if (Get_Tick() - last_read_time >= 2000) 
        {
            last_read_time = Get_Tick(); //Ê±¼äµ½ÁËÖ®ºó¸üÐÂÊ±¼ä´Á
            
            //Read_DHT11 ÄÚ²¿ÓÐ20-30msµÄDWTËÀµÈÑÓ³Ù
            //µ«ÊÇÖ»ÔÚÕâ¸ö2ÃëµÄ½ÚµãÖ´ÐÐÒ»´Î£¬¶ÔÍøÒ³¼¸ºõÃ»ÓÐÓ°Ïì
            res = Read_DHT11(&myDHT11Data); 
        }

        // -----------------------------------------------------
//B:Ã¿5Ãë´òÓ¡Ò»´ÎÎÂ¶ÈÊª¶È£¨·Ç×èÈû£©
        // -----------------------------------------------------
        if (Get_Tick() - last_print_time >= 5000)
        {
            last_print_time = Get_Tick(); //¸üÐÂÊ±¼ä´Á
            
            if (res == 1) // 1´ú±í¶ÁÈ¡³É¹¦
            {
                sprintf(send_buffer, "Success: T:%d.%d C, H:%d.%d %%\r\n", 
                        myDHT11Data.temp_int, myDHT11Data.temp_deci, 
                        myDHT11Data.humi_int, myDHT11Data.humi_deci);
            }
            else 
            {
                sprintf(send_buffer, "Read Failed\r\n");
            }
            Serial_SendString(send_buffer); //·¢ËÍµ½´®¿Ú ¸øesp32
        }

        // -----------------------------------------------------
// C:ËæÊ±ÏìÓ¦ÍøÒ³·¢À´µÄÖ¸Áî£¨¼°Ê±ÏìÓ¦£©
        // -----------------------------------------------------
        // Õâ¸öifÓï¾äÃ¿Ãë¿ÉÒÔÖ´ÐÐ¼¸Ê®Íò´Î£¬Ò»µ©½ÓÊÕµ½Ö¸Áî£¬¿ÉÒÔË²¼äµãµÆ
        if (Serial_GetRxFlag() == 1) 
        {
            cmd = Serial_GetRxData();
      ////ÏÈ½øÐÐÄ£Ê½µÄÅÐ¶Ï
            if (cmd == '1') {
                work_mode = MODE_SINGLE; //µ¥µÆ
							  //Ñ¡¹ØµôËùÓÐµÆ Îª¿ªµ¥¶ÀµÄµÆÒý½ÅPA1×¼±¸
							  GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 
    | GPIO_Pin_7);
							  GPIO_ResetBits(GPIOA, GPIO_Pin_1); //ÊÕµ½1Ê± À­µÍÒý½ÅµãµÆ
            } 
            else if (cmd == '0') {
                work_mode = MODE_OFF;//È«Ãð
							  GPIO_SetBits(GPIOA, GPIO_Pin_1| GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 
    | GPIO_Pin_7);  //ÊÕµ½0Ê± À­¸ßÒý½ÅÏ¨µÆ
            }
						else if (cmd == '2') {
							  work_mode = MODE_WATERFALL;
							  water_step = 0;//²½öO¹éÁã
							  last_water_time = Get_Tick();
						
        }
			}
//D:·Ç×èÈûµÄÁ÷Ë®µ
			      if(work_mode == MODE_WATERFALL)
						{
						    if(Get_Tick () - last_water_time >= 500)
								{
									 last_water_time = Get_Tick();
									//»¹ÊÇÏÈÏ¨ÃðËùÓÐµÆ
									 GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 
    | GPIO_Pin_7);
									 switch(water_step)
                  {
                    case 0: GPIO_ResetBits(GPIOA, GPIO_Pin_1); break;
                    case 1: GPIO_ResetBits(GPIOA, GPIO_Pin_4); break;
                    case 2: GPIO_ResetBits(GPIOA, GPIO_Pin_5); break;
                    case 3: GPIO_ResetBits(GPIOA, GPIO_Pin_6); break;
                    case 4: GPIO_ResetBits(GPIOA, GPIO_Pin_7); break;
                  }
									
									water_step++;
									if(water_step >= 5)water_step = 0;
								}
						
						
						
						}
        
    }
	
}