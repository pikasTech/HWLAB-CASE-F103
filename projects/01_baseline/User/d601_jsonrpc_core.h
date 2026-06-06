#ifndef D601_JSONRPC_CORE_H
#define D601_JSONRPC_CORE_H

#include <stdint.h>

#define D601_JRPC_ERR_PARSE     (-32700)
#define D601_JRPC_ERR_INVALID   (-32600)
#define D601_JRPC_ERR_METHOD    (-32601)
#define D601_JRPC_ERR_PARAMS    (-32602)
#define D601_JRPC_ERR_INTERNAL  (-32603)

#define D601_JRPC_MAX_PARAMS    8U
#define D601_JRPC_TEXT_MAX      64U
#define D601_JRPC_METHOD_MAX    16U

typedef enum {
    D601_JRPC_PARAM_NONE = 0,
    D601_JRPC_PARAM_STRING,
    D601_JRPC_PARAM_INT,
    D601_JRPC_PARAM_BOOL,
    D601_JRPC_PARAM_RAW
} d601_jsonrpc_param_type_t;

typedef struct {
    d601_jsonrpc_param_type_t type;
    char text[D601_JRPC_TEXT_MAX];
    int32_t int_value;
    uint8_t bool_value;
} d601_jsonrpc_param_t;

typedef struct {
    char method[D601_JRPC_METHOD_MAX];
    char path[D601_JRPC_TEXT_MAX];
    int32_t id;
    uint8_t param_count;
    d601_jsonrpc_param_t params[D601_JRPC_MAX_PARAMS];
} d601_jsonrpc_request_t;

typedef struct {
    int32_t code;
    const char *message;
} d601_jsonrpc_error_t;

typedef int (*d601_jsonrpc_route_fn)(const d601_jsonrpc_request_t *request,
                                     char *result_json,
                                     uint16_t result_size,
                                     d601_jsonrpc_error_t *error);

int d601_jsonrpc_handle(const char *request_text,
                        char *response_text,
                        uint16_t response_size,
                        d601_jsonrpc_route_fn route);

const char *d601_jsonrpc_param_text(const d601_jsonrpc_param_t *param);
int d601_jsonrpc_param_to_bool(const d601_jsonrpc_param_t *param, uint8_t *value);
int d601_jsonrpc_str_equal_ci(const char *a, const char *b);

#endif
