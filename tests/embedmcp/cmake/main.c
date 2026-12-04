// SPDX-License-Identifier: MIT

#include <embed_mcp.h>
#include <cjson/cJSON.h>
#include <windows.h>

#include <stdbool.h>
#include <string.h>

static cJSON *echo(const cJSON *arguments)
{
    const cJSON *text = cJSON_GetObjectItemCaseSensitive(arguments, "text");
    return cJSON_IsString(text) ? cJSON_Duplicate(text, false) : NULL;
}

static int capture(const char *json, size_t length, void *context)
{
    cJSON **response = context;
    *response = cJSON_ParseWithLength(json, length);
    return *response ? 0 : -1;
}

static int verify(embed_mcp_server_t *server, const char *request, const char *key, const char *expected)
{
    cJSON *response = NULL;
    int status = embed_mcp_dispatch(server, request, strlen(request), capture, &response);
    const cJSON *result = cJSON_GetObjectItemCaseSensitive(response, "result");
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(result, key);
    const char *value = cJSON_GetStringValue(item);
    int ok = status == 0 && value && strcmp(value, expected) == 0;
    cJSON_Delete(response);
    return ok;
}

int main(void)
{
    cJSON *number = cJSON_Parse("1.25e-2");
    char *encoded = number ? cJSON_PrintUnformatted(number) : NULL;
    cJSON *decoded = encoded ? cJSON_Parse(encoded) : NULL;
    int matches = cJSON_IsNumber(decoded) && decoded->valuedouble == 0.0125;
    cJSON_Delete(decoded);
    cJSON_Delete(number);
    cJSON_free(encoded);
    if (!matches) {
        DbgPrint("EMBEDMCP_SMOKE_FAILURE number conversion\n");
        Sleep(1000);
        return 1;
    }
    const embed_mcp_config_t config = {.name = "embedmcp-smoke", .version = "1.0"};
    embed_mcp_server_t *server = embed_mcp_create(&config);
    if (!server) {
        DbgPrint("EMBEDMCP_SMOKE_FAILURE create\n");
        Sleep(1000);
        return 1;
    }
    cJSON *schema = cJSON_Parse("{\"type\":\"object\",\"required\":[\"text\"],"
                                "\"properties\":{\"text\":{\"type\":\"string\"}}}");
    int result = embed_mcp_add_tool_with_schema(server, "echo", "Echo text", schema, echo);
    cJSON_Delete(schema);
    if (result != 0 || !verify(server, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\","
                                       "\"params\":{\"protocolVersion\":\"2025-11-25\"}}",
                               "protocolVersion", "2025-11-25")) {
        DbgPrint("EMBEDMCP_SMOKE_FAILURE initialize\n");
        embed_mcp_destroy(server);
        Sleep(1000);
        return 1;
    }
    const char request[] = "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\","
                           "\"params\":{\"name\":\"echo\",\"arguments\":{\"text\":\"guest\"}}}";
    cJSON *response = NULL;
    result = embed_mcp_dispatch(server, request, sizeof(request) - 1, capture, &response);
    const cJSON *content = cJSON_GetObjectItemCaseSensitive(
        cJSON_GetObjectItemCaseSensitive(response, "result"), "content");
    const char *value = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(content, 0), "text"));
    int ok = result == 0 && value && strstr(value, "guest");
    cJSON_Delete(response);
    embed_mcp_destroy(server);
    DbgPrint(ok ? "EMBEDMCP_SMOKE_PASS\n" : "EMBEDMCP_SMOKE_FAILURE tool call\n");
    Sleep(1000);
    return ok ? 0 : 1;
}
