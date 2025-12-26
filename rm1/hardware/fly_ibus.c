/*
 * fly_ibus.c
 *
 *  Created on: Feb 13, 2022
 *      Author: LX
 */

#include "fly_ibus.h"

uint8_t rx_buffer[32] = {0};
volatile uint16_t channel[IBUS_USER_CHANNELS] = {0};
volatile uint16_t checksum_cal, checksum_ibus;

void IBUS_INIT()
{
	HAL_UART_Receive_IT(IBUS_UART, rx_buffer, 32);
}
/*
void IBUS_READ_CHANNEL(uint8_t user_channels)
{
	uint16_t channel_buffer[IBUS_MAX_CHANNLES] = {0};

	if(rx_buffer[0] == IBUS_LENGTH && rx_buffer[1] == IBUS_COMMAND40)
	{
		checksum_cal = 0xffff - rx_buffer[0] - rx_buffer[1];

		for(int i = 0; i < IBUS_MAX_CHANNLES; i++)
		{
			channel_buffer[i] = (uint16_t)(rx_buffer[i * 2 + 3] << 8 | rx_buffer[i * 2 + 2]);
			checksum_cal = checksum_cal - rx_buffer[i * 2 + 3] - rx_buffer[i * 2 + 2];
		}

		checksum_ibus = rx_buffer[31] << 8 | rx_buffer[30];

		if(checksum_cal == checksum_ibus)
		{
			for(int j = 0; j < user_channels; j++)
			{
				channel[j] = channel_buffer[j];
			}
		}
	}


	HAL_UART_Receive_IT(IBUS_UART, rx_buffer, 32);
}*/
void IBUS_READ_CHANNEL(uint8_t user_channels)
{
    // 定义最大通道数限制防止越界
    #define MAX_CHANNELS ((32 - 2) / 2)

    if (user_channels > MAX_CHANNELS || user_channels > IBUS_MAX_CHANNLES) {
        HAL_UART_Receive_IT(IBUS_UART, rx_buffer, 32);
        return;
    }

    if(rx_buffer[0] == IBUS_LENGTH && rx_buffer[1] == IBUS_COMMAND40)
    {
        uint16_t checksum_cal = 0xffff - rx_buffer[0] - rx_buffer[1];
        uint16_t temp_val;

        for(int i = 0; i < IBUS_MAX_CHANNLES; i++)
        {
            uint8_t low_byte = rx_buffer[i * 2 + 2];
            uint8_t high_byte = rx_buffer[i * 2 + 3];
            temp_val = (uint16_t)(high_byte << 8 | low_byte);
            checksum_cal -= (high_byte + low_byte);

            // 如果是有效通道，则立即写入最终目标
            if(i < user_channels)
                channel[i] = temp_val;
        }

        uint16_t checksum_ibus = (uint16_t)(rx_buffer[31] << 8 | rx_buffer[30]);

        if(checksum_cal == checksum_ibus)
        {
            // 校验正确，准备下次接收
            HAL_UART_Receive_IT(IBUS_UART, rx_buffer, 32);
            return;
        }
    }

    // 校验失败也应重启接收等待下一帧
    HAL_UART_Receive_IT(IBUS_UART, rx_buffer, 32);
}
