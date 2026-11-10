#include "page.h"
#include "headfile.h"
uint8_t page;

void page_init(void)
{
    static uint8_t last_page = 255;
    if(page == last_page)
    {
        return;
    }

    LCD_Clear(Black);

    if(page == 0)
    {
        LCD_DisplayStringLine(Line0,(uint8_t *)"PAGE 1");
        LCD_DisplayStringLine(Line2,(uint8_t *)"hello lanqiaobei");
    }
    else if(page == 1)
    {
        LCD_DisplayStringLine(Line0,(uint8_t *)"PAGE 2");
        LCD_DisplayStringLine(Line2,(uint8_t *)"LCD test");
    }
    LCD_DisplayStringLine(Line8,(uint8_t *)"B1:PAGE1 B2:PAGE2");

    last_page = page;
}   
