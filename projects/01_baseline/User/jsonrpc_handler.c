#include "jsonrpc_handler.h"
#include "d601_board_api.h"
#include "d601_comm_serial.h"
#include "d601_jsonrpc_core.h"

#define D601_JSONRPC_REQ_MAX   256U
#define D601_JSONRPC_RESP_MAX  1024U

void jsonrpc_process(void)
{
    static char request[D601_JSONRPC_REQ_MAX];
    static char response[D601_JSONRPC_RESP_MAX];
    int len;

    len = d601_comm_serial_poll(request, sizeof(request));
    if (len <= 0) {
        return;
    }

    (void)d601_jsonrpc_handle(request, response, sizeof(response), d601_board_api_handle);
    d601_comm_serial_send_text(response);
}
