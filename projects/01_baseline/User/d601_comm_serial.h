#ifndef D601_COMM_SERIAL_H
#define D601_COMM_SERIAL_H

#include <stdint.h>

void d601_comm_serial_init(void);
int d601_comm_serial_poll(char *buffer, uint16_t buffer_size);
void d601_comm_serial_send_text(const char *text);

#endif
