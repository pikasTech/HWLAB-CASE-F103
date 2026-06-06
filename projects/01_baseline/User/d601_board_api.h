#ifndef D601_BOARD_API_H
#define D601_BOARD_API_H

#include "d601_jsonrpc_core.h"

int d601_board_api_handle(const d601_jsonrpc_request_t *request,
                          char *result_json,
                          uint16_t result_size,
                          d601_jsonrpc_error_t *error);

#endif
