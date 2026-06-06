#include "d601_jsonrpc_core.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
        ++p;
    }
    return p;
}

static const char *find_key(const char *json, const char *key)
{
    char pattern[32];
    const char *p;

    (void)snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    p = json;
    while ((p = strstr(p, pattern)) != 0) {
        const char *q = skip_ws(p + strlen(pattern));
        if (*q == ':') {
            return skip_ws(q + 1);
        }
        ++p;
    }
    return 0;
}

static int parse_json_string(const char **cursor, char *out, uint16_t out_size)
{
    const char *p = skip_ws(*cursor);
    uint16_t i = 0;

    if (*p != '"' || out_size == 0U) {
        return -1;
    }
    ++p;
    while (*p != '\0' && *p != '"') {
        if (*p == '\\' && p[1] != '\0') {
            ++p;
        }
        if (i + 1U < out_size) {
            out[i++] = *p;
        }
        ++p;
    }
    if (*p != '"') {
        return -1;
    }
    out[i] = '\0';
    *cursor = p + 1;
    return 0;
}

static int parse_json_int(const char **cursor, int32_t *out)
{
    const char *p = skip_ws(*cursor);
    int32_t value = 0;
    int32_t sign = 1;
    uint8_t has_digit = 0;

    if (*p == '-') {
        sign = -1;
        ++p;
    } else if (*p == '+') {
        ++p;
    }

    while (*p >= '0' && *p <= '9') {
        has_digit = 1;
        value = (value * 10) + (int32_t)(*p - '0');
        ++p;
    }
    if (!has_digit) {
        return -1;
    }

    *out = value * sign;
    *cursor = p;
    return 0;
}

static int parse_json_bool(const char **cursor, uint8_t *out)
{
    const char *p = skip_ws(*cursor);

    if (strncmp(p, "true", 4) == 0) {
        *out = 1U;
        *cursor = p + 4;
        return 0;
    }
    if (strncmp(p, "false", 5) == 0) {
        *out = 0U;
        *cursor = p + 5;
        return 0;
    }
    return -1;
}

static int copy_raw_param(const char **cursor, char *out, uint16_t out_size)
{
    const char *p = skip_ws(*cursor);
    uint16_t i = 0;
    int depth = 0;
    uint8_t in_string = 0;
    uint8_t escaped = 0;

    while (*p != '\0') {
        char ch = *p;
        if (escaped) {
            escaped = 0;
        } else if (ch == '\\') {
            escaped = 1;
        } else if (ch == '"') {
            in_string = (uint8_t)!in_string;
        } else if (!in_string) {
            if (ch == '[' || ch == '{') {
                ++depth;
            } else if (ch == ']' || ch == '}') {
                if (depth == 0) {
                    break;
                }
                --depth;
            } else if (ch == ',' && depth == 0) {
                break;
            }
        }

        if (i + 1U < out_size) {
            out[i++] = ch;
        }
        ++p;
    }
    out[i] = '\0';
    *cursor = p;
    return i > 0U ? 0 : -1;
}

static int parse_param(const char **cursor, d601_jsonrpc_param_t *param)
{
    const char *p = skip_ws(*cursor);

    memset(param, 0, sizeof(*param));
    if (*p == '"') {
        param->type = D601_JRPC_PARAM_STRING;
        if (parse_json_string(&p, param->text, sizeof(param->text)) != 0) {
            return -1;
        }
    } else if ((*p == '-') || (*p == '+') || (*p >= '0' && *p <= '9')) {
        param->type = D601_JRPC_PARAM_INT;
        if (parse_json_int(&p, &param->int_value) != 0) {
            return -1;
        }
        (void)snprintf(param->text, sizeof(param->text), "%ld", (long)param->int_value);
    } else if (strncmp(p, "true", 4) == 0 || strncmp(p, "false", 5) == 0) {
        param->type = D601_JRPC_PARAM_BOOL;
        if (parse_json_bool(&p, &param->bool_value) != 0) {
            return -1;
        }
        (void)snprintf(param->text, sizeof(param->text), "%s", param->bool_value ? "true" : "false");
    } else {
        param->type = D601_JRPC_PARAM_RAW;
        if (copy_raw_param(&p, param->text, sizeof(param->text)) != 0) {
            return -1;
        }
    }

    *cursor = p;
    return 0;
}

static int parse_params(const char *json, d601_jsonrpc_request_t *request)
{
    const char *p = find_key(json, "params");
    d601_jsonrpc_param_t first;

    if (p == 0 || *p != '[') {
        return -1;
    }
    ++p;
    p = skip_ws(p);

    if (*p == ']') {
        return -1;
    }

    if (parse_param(&p, &first) != 0 || first.type != D601_JRPC_PARAM_STRING) {
        return -1;
    }
    (void)snprintf(request->path, sizeof(request->path), "%s", first.text);

    p = skip_ws(p);
    while (*p == ',' && request->param_count < D601_JRPC_MAX_PARAMS) {
        ++p;
        if (parse_param(&p, &request->params[request->param_count]) != 0) {
            return -1;
        }
        ++request->param_count;
        p = skip_ws(p);
    }

    p = skip_ws(p);
    return (*p == ']') ? 0 : -1;
}

static int parse_request(const char *json, d601_jsonrpc_request_t *request)
{
    const char *p;

    memset(request, 0, sizeof(*request));
    request->id = 0;

    p = find_key(json, "id");
    if (p != 0) {
        (void)parse_json_int(&p, &request->id);
    }

    p = find_key(json, "method");
    if (p == 0 || parse_json_string(&p, request->method, sizeof(request->method)) != 0) {
        return -1;
    }

    if (d601_jsonrpc_str_equal_ci(request->method, "GET") ||
        d601_jsonrpc_str_equal_ci(request->method, "PUT")) {
        return parse_params(json, request);
    }

    return 0;
}

static int build_error(char *response, uint16_t response_size, int32_t id, int32_t code, const char *message)
{
    return snprintf(response,
                    response_size,
                    "{\"result\":null,\"error\":{\"code\":%ld,\"message\":\"%s\"},\"id\":%ld}\r\n",
                    (long)code,
                    message != 0 ? message : "error",
                    (long)id);
}

int d601_jsonrpc_handle(const char *request_text,
                        char *response_text,
                        uint16_t response_size,
                        d601_jsonrpc_route_fn route)
{
    static d601_jsonrpc_request_t request;
    static char result_json[768];
    d601_jsonrpc_error_t error;
    int rc;

    if (request_text == 0 || response_text == 0 || response_size == 0U || route == 0) {
        return 0;
    }

    if (parse_request(request_text, &request) != 0) {
        (void)build_error(response_text, response_size, 0, D601_JRPC_ERR_PARSE, "Parse error or invalid request");
        return 0;
    }

    result_json[0] = '\0';
    error.code = D601_JRPC_ERR_INTERNAL;
    error.message = "Internal error";
    rc = route(&request, result_json, sizeof(result_json), &error);
    if (rc != 0) {
        (void)build_error(response_text, response_size, request.id, error.code, error.message);
        return 0;
    }

    if (result_json[0] == '\0') {
        (void)snprintf(result_json, sizeof(result_json), "true");
    }

    (void)snprintf(response_text,
                   response_size,
                   "{\"result\":%s,\"error\":null,\"id\":%ld}\r\n",
                   result_json,
                   (long)request.id);
    return 0;
}

const char *d601_jsonrpc_param_text(const d601_jsonrpc_param_t *param)
{
    if (param == 0) {
        return "";
    }
    return param->text;
}

int d601_jsonrpc_param_to_bool(const d601_jsonrpc_param_t *param, uint8_t *value)
{
    const char *text;

    if (param == 0 || value == 0) {
        return -1;
    }

    if (param->type == D601_JRPC_PARAM_BOOL) {
        *value = param->bool_value ? 1U : 0U;
        return 0;
    }
    if (param->type == D601_JRPC_PARAM_INT) {
        *value = param->int_value != 0 ? 1U : 0U;
        return 0;
    }

    text = param->text;
    if (d601_jsonrpc_str_equal_ci(text, "1") ||
        d601_jsonrpc_str_equal_ci(text, "true") ||
        d601_jsonrpc_str_equal_ci(text, "set") ||
        d601_jsonrpc_str_equal_ci(text, "high") ||
        d601_jsonrpc_str_equal_ci(text, "on")) {
        *value = 1U;
        return 0;
    }
    if (d601_jsonrpc_str_equal_ci(text, "0") ||
        d601_jsonrpc_str_equal_ci(text, "false") ||
        d601_jsonrpc_str_equal_ci(text, "reset") ||
        d601_jsonrpc_str_equal_ci(text, "low") ||
        d601_jsonrpc_str_equal_ci(text, "off")) {
        *value = 0U;
        return 0;
    }
    return -1;
}

int d601_jsonrpc_str_equal_ci(const char *a, const char *b)
{
    unsigned char ca;
    unsigned char cb;

    if (a == 0 || b == 0) {
        return 0;
    }

    while (*a != '\0' && *b != '\0') {
        ca = (unsigned char)*a;
        cb = (unsigned char)*b;
        if (tolower(ca) != tolower(cb)) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}
