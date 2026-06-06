#include "d601_board_api.h"
#include "d601_gpio.h"

#include <stdio.h>
#include <string.h>

static int set_error(d601_jsonrpc_error_t *error, int32_t code, const char *message)
{
    if (error != 0) {
        error->code = code;
        error->message = message;
    }
    return -1;
}

static int build_gpio_one(uint8_t index, char *buffer, uint16_t buffer_size)
{
    d601_gpio_info_t info;
    uint8_t value = 0U;

    if (d601_gpio_get_info(index, &info) != 0 || d601_gpio_read(index, &value) != 0) {
        return -1;
    }

    (void)snprintf(buffer,
                   buffer_size,
                   "{\"pin\":\"%s\",\"alias\":\"%s\",\"mode\":\"%s\",\"desc\":\"%s\",\"writable\":%s,\"value\":%u}",
                   info.pin,
                   info.alias,
                   info.mode,
                   info.desc,
                   info.writable ? "true" : "false",
                   (unsigned int)value);
    return 0;
}

static int build_gpio_status(char *buffer, uint16_t buffer_size)
{
    uint8_t i;
    uint16_t used;
    static char item[160];

    used = (uint16_t)snprintf(buffer,
                              buffer_size,
                              "{\"count\":%u,\"pins\":[",
                              (unsigned int)d601_gpio_count());
    for (i = 0U; i < d601_gpio_count(); ++i) {
        if (build_gpio_one(i, item, sizeof(item)) != 0) {
            return -1;
        }
        used = (uint16_t)(used + snprintf(buffer + used,
                                          (uint16_t)(buffer_size - used),
                                          "%s%s",
                                          i == 0U ? "" : ",",
                                          item));
        if (used >= buffer_size) {
            return -1;
        }
    }
    (void)snprintf(buffer + used, (uint16_t)(buffer_size - used), "]}");
    return 0;
}

static int handle_get_gpio(const d601_jsonrpc_request_t *request,
                           char *result_json,
                           uint16_t result_size,
                           d601_jsonrpc_error_t *error)
{
    const char *action;
    const char *pin_name;
    uint8_t index;

    if (request->param_count == 0U) {
        return build_gpio_status(result_json, result_size);
    }

    action = d601_jsonrpc_param_text(&request->params[0]);
    if (d601_jsonrpc_str_equal_ci(action, "status") || d601_jsonrpc_str_equal_ci(action, "list")) {
        return build_gpio_status(result_json, result_size);
    }

    if (d601_jsonrpc_str_equal_ci(action, "read")) {
        if (request->param_count < 2U) {
            return set_error(error, D601_JRPC_ERR_PARAMS, "Missing GPIO pin");
        }
        pin_name = d601_jsonrpc_param_text(&request->params[1]);
    } else {
        pin_name = action;
    }

    if (d601_gpio_find(pin_name, &index) != 0) {
        return set_error(error, D601_JRPC_ERR_PARAMS, "Unknown GPIO pin");
    }
    if (build_gpio_one(index, result_json, result_size) != 0) {
        return set_error(error, D601_JRPC_ERR_INTERNAL, "GPIO read failed");
    }
    return 0;
}

static int handle_put_gpio(const d601_jsonrpc_request_t *request,
                           char *result_json,
                           uint16_t result_size,
                           d601_jsonrpc_error_t *error)
{
    const char *action;
    const char *pin_name;
    uint8_t index;
    uint8_t value;
    uint8_t value_param_index;

    if (request->param_count == 0U) {
        return set_error(error, D601_JRPC_ERR_PARAMS, "Missing GPIO action");
    }

    action = d601_jsonrpc_param_text(&request->params[0]);
    if (d601_jsonrpc_str_equal_ci(action, "toggle")) {
        if (request->param_count < 2U) {
            return set_error(error, D601_JRPC_ERR_PARAMS, "Missing GPIO pin");
        }
        pin_name = d601_jsonrpc_param_text(&request->params[1]);
        if (d601_gpio_find(pin_name, &index) != 0) {
            return set_error(error, D601_JRPC_ERR_PARAMS, "Unknown GPIO pin");
        }
        if (d601_gpio_toggle(index, &value) != 0) {
            return set_error(error, D601_JRPC_ERR_INTERNAL, "GPIO toggle failed");
        }
        return build_gpio_one(index, result_json, result_size);
    }

    if (d601_jsonrpc_str_equal_ci(action, "write")) {
        if (request->param_count < 3U) {
            return set_error(error, D601_JRPC_ERR_PARAMS, "Missing GPIO pin or value");
        }
        pin_name = d601_jsonrpc_param_text(&request->params[1]);
        value_param_index = 2U;
    } else {
        if (request->param_count < 2U) {
            return set_error(error, D601_JRPC_ERR_PARAMS, "Missing GPIO value");
        }
        pin_name = action;
        value_param_index = 1U;
    }

    if (d601_gpio_find(pin_name, &index) != 0) {
        return set_error(error, D601_JRPC_ERR_PARAMS, "Unknown GPIO pin");
    }
    if (d601_jsonrpc_param_to_bool(&request->params[value_param_index], &value) != 0) {
        return set_error(error, D601_JRPC_ERR_PARAMS, "Invalid GPIO value");
    }
    if (d601_gpio_write(index, value) != 0) {
        return set_error(error, D601_JRPC_ERR_INTERNAL, "GPIO write failed");
    }

    return build_gpio_one(index, result_json, result_size);
}

static int handle_api(char *result_json, uint16_t result_size)
{
    (void)snprintf(result_json,
                   result_size,
                   "{\"project\":\"D601-F103\",\"jsonrpc\":\"1.0\",\"routes\":["
                   "\"GET api\","
                   "\"GET system/status\","
                   "\"GET hardware/gpio [status|list|read <pin>]\","
                   "\"PUT hardware/gpio [write] <pin> <0|1|high|low|on|off>\","
                   "\"PUT hardware/gpio toggle <pin>\""
                   "]}");
    return 0;
}

static int handle_system_status(char *result_json, uint16_t result_size)
{
    (void)snprintf(result_json,
                   result_size,
                   "{\"project\":\"D601-F103\",\"jsonrpc\":\"1.0\",\"gpio_count\":%u,\"transport_ready\":true}",
                   (unsigned int)d601_gpio_count());
    return 0;
}

int d601_board_api_handle(const d601_jsonrpc_request_t *request,
                          char *result_json,
                          uint16_t result_size,
                          d601_jsonrpc_error_t *error)
{
    if (request == 0 || result_json == 0 || result_size == 0U) {
        return set_error(error, D601_JRPC_ERR_INTERNAL, "Invalid API context");
    }

    if (d601_jsonrpc_str_equal_ci(request->method, "rpc.ping")) {
        (void)snprintf(result_json, result_size, "\"pong\"");
        return 0;
    }

    if (d601_jsonrpc_str_equal_ci(request->method, "GET")) {
        if (d601_jsonrpc_str_equal_ci(request->path, "api")) {
            return handle_api(result_json, result_size);
        }
        if (d601_jsonrpc_str_equal_ci(request->path, "system/status")) {
            return handle_system_status(result_json, result_size);
        }
        if (d601_jsonrpc_str_equal_ci(request->path, "hardware/gpio")) {
            return handle_get_gpio(request, result_json, result_size, error);
        }
        return set_error(error, D601_JRPC_ERR_METHOD, "Route not found");
    }

    if (d601_jsonrpc_str_equal_ci(request->method, "PUT")) {
        if (d601_jsonrpc_str_equal_ci(request->path, "hardware/gpio")) {
            return handle_put_gpio(request, result_json, result_size, error);
        }
        return set_error(error, D601_JRPC_ERR_METHOD, "Route not found");
    }

    return set_error(error, D601_JRPC_ERR_METHOD, "Method not found");
}
