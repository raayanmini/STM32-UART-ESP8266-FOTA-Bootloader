#include "stm32f4xx.h"

void delay(int n)
{
	volatile int i;
	for(i=0; i<16000*n; i++);
}	
char  * itoa(int num)
{
    static char  rev[10];
    int i = 0, temp, neg = 0;
		int start=0,end;

    if(num == 0)
    {
        rev[0] = '0';
        rev[1] = '\0';
        return rev;
    }

    if(num < 0)
    {
        neg = 1;
        num = -num;
    }

    while(num)
    {
        temp = num % 10;
        num /= 10;
        rev[i++] = '0' + temp;
    }

    if(neg)
        rev[i++] = '-';

    rev[i] = '\0';

    start = 0;
		end = i - 1;
    while(start < end)
    {
        temp = rev[start];
        rev[start] = rev[end];
        rev[end] = temp;
        start++; 
        end--;
    }

    return rev;
}
		
void high(char  data)
{
	data = data>>4;
	GPIOB->ODR &= 0XFFFFFFF0;
	GPIOB->ODR |= data;
	GPIOB->ODR |= 1<<8;//GATE OPEN
	delay(1);
	GPIOB->ODR &= ~(1<<8);//GATE CLOSE
}
void low(char  data)
{
	data &= 0X0F;
	GPIOB->ODR &= 0XFFFFFFF0;//CLEAR
	GPIOB->ODR |= data;
	GPIOB->ODR |= 1<<8;//GATE OPEN
	delay(1);
	GPIOB->ODR &= ~(1<<8);//GATE CLOSE
}
void sdata(char  data)
{
	GPIOB->ODR |= 1<<4;//DATA MODE
	high(data);
	low(data);
}
void scmd(char  data)
{
	
	GPIOB->ODR &= ~(1<<4);//CMD MODE
	high(data);
	low(data);
}
void lcd_init(void)
{
	delay(20);
	scmd(0x33);
	delay(1);
	scmd(0x32);
	scmd(0x0C);
	scmd(0x01);//clear
}
void string(char  * data)
{
	while(*data != '\0')
	{
		sdata(*data);
		data++;
	}
}
void lcd_gpio(void)
{
		RCC->AHB1ENR |= 1<<1;//PORT B ENABLE
		GPIOB->MODER &= ~((3<<(0*2)) | (3<<(1*2)) |(3<<(2*2)) | (3<<(3*2)) | (3<<(4*2)) | (3<<(5*2)) |(3<<(8*2)));
		GPIOB->MODER |= ((1<<(0*2)) | (1<<(1*2)) |(1<<(2*2)) | (1<<(3*2)) | (1<<(4*2)) | (1<<(5*2)) |(1<<(8*2)));
}
void pod(char  * data)
{
	scmd(0x01);//clear
		
		string(data);
	
}
void lcd_start()
{
		lcd_gpio();
		lcd_init();
}

