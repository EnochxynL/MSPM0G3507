#include "ti_msp_dl_config.h"
#include "delay.h"
#include "LCD/lcd_init.h"
#include "LCD/lcd.h"
#include "LCD/pic.h"
#include "LCD/bsp_spi.h"
#include <stdint.h>
#include <stdio.h>


int main(void)
{
	unsigned char buff[10] = {0};
	
	//开发板初始化 Development board initialization
	// SYSCFG初始化 SYSCFG Initialization
	SYSCFG_DL_init();
	//清除串口中断标志 Clear the serial port interrupt flag
	NVIC_ClearPendingIRQ(UART_0_INST_INT_IRQN);
	//使能串口中断 Enable serial port interrupt
	NVIC_EnableIRQ(UART_0_INST_INT_IRQN);
	
	printf("Board Init [[ ** LCKFB ** ]]\r\n");

	delay_ms(100);//等待部署 Waiting for deployment
	
	//读取W25Q32的ID Read the ID of W25Q32
	printf("ID = %X\r\n",W25Q32_readID());

	//读取0地址的5个字节数据到buff Read 5 bytes of data from address 0 to buff
	W25Q32_read(buff, 0, 7);

	//串口输出读取的数据 Serial port outputs the read data
	printf("buff = %s\r\n",buff);

	//往0地址写入5个字节长度的数据 ABCD Write 5 bytes of data ABCD to address 0
	W25Q32_write("Yahboom", 0, 7);
	delay_ms(100);

	//读取0地址的5个字节数据到buff Read 5 bytes of data from address 0 to buff
	W25Q32_read(buff, 0, 7);
	
	//串口输出读取的数据 Serial port outputs the read data
	printf("buff = %s\r\n",buff);
				
	SYSCFG_DL_init();
	
	LCD_Init();//LCD初始化 LCD Initialization
	LCD_Fill(0,0,LCD_W,LCD_H,WHITE);	
	LCD_ShowPicture(20,45,120,29,gImage_pic1);
	LCD_ShowString(10,0,"Hello!",BLACK,WHITE,16,0);
	LCD_ShowChinese(50,20,"亚博智能",BLACK,WHITE,16,0);
	
    // 显示 buff 中的内容在同一行上 Display the contents of buff on the same line
    int x = 54;  // 起始 x 坐标 Starting x coordinate
    for (int i = 0; i < 7; i++) 
		{
        char str[2] = {buff[i], '\0'};  // 每次取一个字符 Take one character at a time
        LCD_ShowString(x, 36, str,BLACK, WHITE, 16, 0);  // 显示字符 Display Characters
        x += 8;  // 每个字符的宽度为 8，x 坐标向右偏移 Each character is 8 wide and has an x-coordinate offset to the right.
    }

	while (1)
	{

	}
}

#define RE_0_BUFF_LEN_MAX	128

volatile uint8_t  recv0_buff[RE_0_BUFF_LEN_MAX] = {0};
volatile uint16_t recv0_length = 0;
volatile uint8_t  recv0_flag = 0;

//串口发送单个字符 Send a single character through the serial port
void uart0_send_char(char ch)
{
	//当串口0忙的时候等待，不忙的时候再发送传进来的字符
	// Wait when serial port 0 is busy, and send the incoming characters when it is not busy
	while( DL_UART_isBusy(UART_0_INST) == true );
	//发送单个字符 Send a single character
	DL_UART_Main_transmitData(UART_0_INST, ch);

}
//串口发送字符串 Send string via serial port
void uart0_send_string(char* str)
{
	//当前字符串地址不在结尾 并且 字符串首地址不为空
	// The current string address is not at the end and the string's first address is not empty
	while(*str!=0&&str!=0)
	{
		//发送字符串首地址中的字符，并且在发送完成之后首地址自增
		// Send the characters in the first address of the string, and the first address will increment automatically after the sending is completed.
		uart0_send_char(*str++);
	}
}


#if !defined(__MICROLIB)
//不使用微库的话就需要添加下面的函数
//If you don't use the micro library, you need to add the following function
#if (__ARMCLIB_VERSION <= 6000000)
//如果编译器是AC5  就定义下面这个结构体
//If the compiler is AC5, define the following structure
struct __FILE
{
	int handle;
};
#endif

FILE __stdout;

//定义_sys_exit()以避免使用半主机模式 Define _sys_exit() to avoid using semihosting mode
void _sys_exit(int x)
{
	x = x;
}
#endif


//printf函数重定义 printf function redefinition
int fputc(int ch, FILE *stream)
{
	//当串口0忙的时候等待，不忙的时候再发送传进来的字符
	// Wait when serial port 0 is busy, and send the incoming characters when it is not busy
	while( DL_UART_isBusy(UART_0_INST) == true );
	
	DL_UART_Main_transmitData(UART_0_INST, ch);
	
	return ch;
}

//串口的中断服务函数 Serial port interrupt service function
void UART_0_INST_IRQHandler(void)
{
	uint8_t receivedData = 0;
	
	//如果产生了串口中断 If a serial port interrupt occurs
	switch( DL_UART_getPendingInterrupt(UART_0_INST) )
	{
		case DL_UART_IIDX_RX://如果是接收中断 If it is a receive interrupt
			
			// 接收发送过来的数据保存 Receive and save the data sent
			receivedData = DL_UART_Main_receiveData(UART_0_INST);

			// 检查缓冲区是否已满 Check if the buffer is full
			if (recv0_length < RE_0_BUFF_LEN_MAX - 1)
			{
				recv0_buff[recv0_length++] = receivedData;

				// 将保存的数据再发送出去，不想回传可以注释掉
				//Send the saved data again. If you don’t want to send it back, you can comment it out.
				uart0_send_char(receivedData);
			}
			else
			{
				recv0_length = 0;
			}

			// 标记接收标志 Mark receiving flag
			recv0_flag = 1;
		
			break;
		
		default://其他的串口中断 Other serial port interrupts
			break;
	}
}
