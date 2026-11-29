#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "Dht11.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"

/**
  * @brief  初始化DHT11的GPIO引脚
  * @param  无
  * @retval 无
  */
void DHT11_GPIO_Config(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(DHT11_Out_RCC, ENABLE); 
  	GPIO_InitStructure.GPIO_Pin = DHT11_Out_Pin;	
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   
  	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
  	GPIO_Init(DHT11, &GPIO_InitStructure);		  

	GPIO_SetBits(DHT11, DHT11_Out_Pin);	 
}

/**
  * @brief  将DHT11引脚设为上拉输入模式
  * @param  无
  * @retval 无
  */
static void DHT11_Mode_IPU(void)
{
 	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Pin = DHT11_Out_Pin;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU ; 
	GPIO_Init(DHT11, &GPIO_InitStructure);	 
}

/**
  * @brief  将DHT11引脚设为推挽输出模式
  * @param  无
  * @retval 无
  */
static void DHT11_Mode_Out_PP(void)
{
 	GPIO_InitTypeDef GPIO_InitStructure;
  	GPIO_InitStructure.GPIO_Pin = DHT11_Out_Pin;	
  	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;   
  	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  	GPIO_Init(DHT11, &GPIO_InitStructure);	 	 
}

/**
  * @brief  读取一个字节的数据 ( 增加了超时退出机制，防止死循环)
  * @param  无
  * @retval 读取到的字节
  */
static uint8_t Read_Byte(void)
{
	uint8_t i, temp = 0;
	uint16_t timeout = 0; // 超时计数器

	for (i = 0; i < 8; i++)    
	{	 
		timeout = 0;
		// 等待50us低电平结束
		while (DHT11_DATA_IN() == Bit_RESET)
		{
			timeout++;
			if(timeout > 2000) return 0; // 强制退出防止卡死
		}

		Delay_us(60);    	  

		// 判断高电平持续时间
		if (DHT11_DATA_IN() == Bit_SET)
		{
			timeout = 0;
			// 等待高电平结束
			while(DHT11_DATA_IN() == Bit_SET)
			{
				timeout++;
				if(timeout > 2000) return 0; // ⚠️ 强制退出防止卡死
			}
			temp |= (uint8_t)(0x01 << (7 - i));
		}
		else
		{			   
			temp &= (uint8_t) ~ (0x01 << (7 - i)); 
		}
	}
	return temp;
}

/**
  * @brief  读取DHT11的温湿度数据 (⚠️ 增加了超时退出机制)
  * @param  DHT11_Data: 存储数据的结构体指针
  * @retval SUCCESS 成功，ERROR 失败
  */
uint8_t Read_DHT11(DHT11_Data_TypeDef *DHT11_Data)
{  
	uint16_t timeout = 0; // ⚠️ 超时计数器

	// 1. 主机发送开始信号
	DHT11_Mode_Out_PP();
	DHT11_DATA_OUT(LOW);
	Delay_ms(18);

	DHT11_DATA_OUT(HIGH); 
	Delay_us(30);  

	// 2. 主机切换为输入，等待DHT11响应
	DHT11_Mode_IPU();

	// 等待DHT11拉低（响应信号），加入超时
	timeout = 0;
	while(DHT11_DATA_IN() == Bit_SET)
	{
		timeout++;
		if(timeout > 2000) return ERROR; // ⚠️ 防止DHT11没接好导致死循环
	}

	// 等待DHT11拉高，准备传输数据，加入超时
	timeout = 0;
	while(DHT11_DATA_IN() == Bit_RESET)
	{
		timeout++;
		if(timeout > 2000) return ERROR; // ⚠️ 防止死循环
	}
	timeout = 0;
	while(DHT11_DATA_IN() == Bit_SET)  // 等待引脚变低
	{
		timeout++;
		if(timeout > 2000) return ERROR; // 超时保护
	}

	// 3. 读取40位数据 (5个字节)
	DHT11_Data->humi_int = Read_Byte();
	DHT11_Data->humi_deci = Read_Byte();
	DHT11_Data->temp_int = Read_Byte();
	DHT11_Data->temp_deci = Read_Byte();
	DHT11_Data->check_sum = Read_Byte();

	// 4. 恢复引脚状态
	DHT11_Mode_Out_PP();
	DHT11_DATA_OUT(HIGH);

	// 5. 校验数据
	if (DHT11_Data->check_sum == DHT11_Data->humi_int + DHT11_Data->humi_deci + DHT11_Data->temp_int + DHT11_Data->temp_deci)
		return SUCCESS;
	else 
		return ERROR;
}