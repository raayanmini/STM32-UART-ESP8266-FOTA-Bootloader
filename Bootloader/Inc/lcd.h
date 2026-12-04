#ifndef LCD_H
#define LCD_H

void delay(int n);
char *itoa(int num);

void high(char data);
void low(char data);

void sdata(char data);
void scmd(char data);

void lcd_init(void);
void string(char *data);

void lcd_gpio(void);
void pod(char *data);
void lcd_start(void);

#endif