#include "d601_comm_serial.h"
#include "./SYSTEM/usart/usart.h"

#include <string.h>

void d601_comm_serial_init(void)
{
    /* USART1 is initialized by the board startup code. */
}

int d601_comm_serial_poll(char *buffer, uint16_t buffer_size)
{
    uint16_t status;
    uint16_t len;

    if (buffer == 0 || buffer_size == 0U) {
        return 0;
    }

    status = g_usart_rx_sta;
    if ((status & 0x8000U) == 0U) {
        return 0;
    }

    len = status & 0x3FFFU;
    if (len >= buffer_size) {
        len = (uint16_t)(buffer_size - 1U);
    }

    if (len > 0U) {
        memcpy(buffer, g_usart_rx_buf, len);
    }
    buffer[len] = '\0';
    g_usart_rx_sta = 0;
    return (int)len;
}

void d601_comm_serial_send_text(const char *text)
{
    uint16_t length;

    if (text == 0) {
        return;
    }

    length = (uint16_t)strlen(text);
    if (length == 0U) {
        return;
    }

    (void)HAL_UART_Transmit(&g_uart1_handle, (uint8_t *)text, length, 1000U);
}
