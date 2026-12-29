#include "bsp_key_fsm.h"
#include "serial_task.h"
#include "usart.h"

static HAL_StatusTypeDef senddata(void)
{
    static uint8_t msg[] = "hello world\n";
    return HAL_UART_Transmit(&huart2,msg,sizeof(msg)-1,10);

}


void serial_task(void)
{
    static TxMode_t mode = Tx_IDLE;
    static uint32_t last = 0;

    uint32_t now = HAL_GetTick();
    uint8_t held = KEY_GetHold(KEY1);
	
		if(KEY_Getshort(KEY1))
		{
			mode = Tx_ONCE;
		}

		if(KEY_Getlong(KEY1))
		{
			mode = held ? Tx_Repeat : Tx_ONCE;
			last = now - SEND_PERIOD_MS;
		}
    switch (mode)
    {
        case Tx_IDLE:
            break;
        case Tx_ONCE:
        {
            if(senddata()!= HAL_BUSY)
            {
                mode = Tx_IDLE;
            }
            break;
        }
        case Tx_Repeat:
        {
            if(!held)
            {
                mode = Tx_IDLE;
                break;
            }
            if(now - last >= SEND_PERIOD_MS)
            {
                if(senddata()!= HAL_BUSY)
                {
                    last = now;
                }
            }
            break;
        }
    }
}