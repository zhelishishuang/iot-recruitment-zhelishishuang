#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_usart.h"
#include "stm32f10x_gpio.H"
#include <stdio.h>
#include "misc.h"

uint8_t Serial_RxData;
uint8_t Serial_RxFlag; //½ÓÊÕ±êÖ¾Î»

void Serial_Init(void)
{ 
	USART_InitTypeDef USART_InitSructure;
	GPIO_InitTypeDef GPIO_InitStructure; 
	NVIC_InitTypeDef NVIC_InitStructture;
	
	// Ê±ÖÓ
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE); 
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE); 

	// Òý½Å³õÊ¼»¯
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);   	
	
	//Òý½ÅÉèÖÃ
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);  
	
	//´®¿ÚÉèÖÃ
	USART_InitSructure.USART_BaudRate = 115200;
	USART_InitSructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitSructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx; 
	USART_InitSructure.USART_Parity = USART_Parity_No;
	USART_InitSructure.USART_StopBits = USART_StopBits_1;
	USART_InitSructure.USART_WordLength = USART_WordLength_8b;
	
	USART_Init(USART2, &USART_InitSructure); //°´ÕÕÉÏÎÄ°Ñ´®¿Ú³õÊ¼»¯
	
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE); //¿ªÆôUSARTµÄ½ÓÊÕÖÕÖÐ¶Ï
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//ÓÅÏÈ¼¶·Ö×é
	
	
	NVIC_InitStructture.NVIC_IRQChannel =  USART2_IRQn; //Ö¸¶¨ÖÐ¶ÏÍ¨µÀ
	NVIC_InitStructture.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructture.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructture.NVIC_IRQChannelSubPriority = 1;
	NVIC_Init(&NVIC_InitStructture);
	
  USART_Cmd(USART2, ENABLE); //Ê¹ÄÜUSART2ÍâÉè
}

//´®¿Ú·¢ËÍµ¥×Ö½Ú
void Serial_SendByte(uint8_t Byte)
{
	USART_SendData(USART2, Byte);
	while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);//×èÈûµÈ´ýµ½¼Ä´æÆ÷·¢Éä¿ÕÐÅºÅ
}

//´®¿Ú·¢ËÍÊý×é
void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
	uint16_t i;
	for (i=0; i< Length; i ++)
	{
	    Serial_SendByte(Array[i]);
	}
}

//´®¿Ú·¢ËÍ×Ö·û´®
void Serial_SendString(char *String)
{
  uint8_t i;
  for (i = 0; String[i] != '\0'; i ++)
  {
	     Serial_SendByte (String[i]);	
	}	
}

//¶¨Òåfputc£¬Ê¹Ö§³Öprintfº¯Êý
int fputc(int ch, FILE *f)
{
  Serial_SendByte(ch);
	return ch;
}

//´®¿Ú½ÓÊÕ±êÖ¾Î»
uint8_t Serial_GetRxFlag(void)
{
   if (Serial_RxFlag == 1)
	 {
	   Serial_RxFlag = 0; // 
		 return 1;
	 }
   return 0;
}

//»ñÈ¡´®¿Ú½ÓÊÕµÄÊý¾Ý
uint8_t Serial_GetRxData(void)
{
   return Serial_RxData; 
}

//USART2ÖÐ¶Ï·þÎñ
void USART2_IRQHandler (void)
{
  if(USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
	{
    Serial_RxData = USART_ReceiveData(USART2);
		Serial_RxFlag = 1;

		USART_ClearITPendingBit(USART2, USART_IT_RXNE);
	}
}

