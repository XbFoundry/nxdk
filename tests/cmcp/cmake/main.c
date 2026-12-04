// SPDX-License-Identifier: MIT

#include <cmcp.h>
#include <cmcp_server.h>
#include <lwip/netif.h>
#include <nxdk/entropy.h>
#include <nxdk/net.h>
#include <xboxkrnl/xboxkrnl.h>

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

/* Deterministic data for the isolated guest test. */
static int test_entropy(void *buffer, size_t length)
{
    static atomic_uint generation;
    unsigned int sequence = atomic_fetch_add_explicit(&generation, 1, memory_order_relaxed);
    unsigned char *bytes = buffer;
    for (size_t i = 0; i < length; ++i) {
        bytes[i] = (unsigned char)(sequence * 31 + i);
    }
    return 0;
}

static int echo(const cmcp_json_t *arguments, void *user_data, cmcp_handler_ctx_t *context,
                cmcp_json_t **content, int *error)
{
    (void)user_data;
    (void)context;
    const cmcp_json_t *text = cmcp_json_object_get(arguments, "text");
    if (!text || text->type != CMCP_JSON_STRING) {
        return CMCP_EINVAL;
    }
    *error = 0;
    *content = cmcp_tool_text_content(text->str.s);
    return *content ? CMCP_OK : CMCP_ENOMEM;
}

int main(void)
{
    cmcp_json_t *number = cmcp_json_parse_cstr("1.25e-2");
    char *encoded = number ? cmcp_json_emit(number) : NULL;
    cmcp_json_t *decoded = encoded ? cmcp_json_parse_cstr(encoded) : NULL;
    int matches = decoded && decoded->type == CMCP_JSON_DOUBLE && decoded->d == 0.0125;
    cmcp_json_free(decoded);
    cmcp_json_free(number);
    free(encoded);
    if (!matches) {
        DbgPrint("CMCP_SMOKE_FAILURE number conversion\n");
        return 1;
    }
    const nx_net_parameters_t network = {.ipv4_mode = NX_NET_DHCP};
    if (nxSetEntropySource(test_entropy) || nxNetInit(&network) || !netif_default) {
        DbgPrint("CMCP_SMOKE_FAILURE networking\n");
        return 1;
    }
    cmcp_server_t *server = cmcp_server_new("cmcp-xbox-smoke", "1.0");
    const cmcp_tool_t tool = {
        .name = "echo",
        .description = "Return the supplied lowercase word",
        .input_schema = "{\"type\":\"object\",\"required\":[\"text\"],\"properties\":{"
                        "\"text\":{\"type\":\"string\",\"pattern\":\"^[a-z]+$\"}}}",
        .handler = echo,
    };
    if (!server || cmcp_server_add_tool(server, &tool) != CMCP_OK) {
        DbgPrint("CMCP_SMOKE_FAILURE tools\n");
        return 1;
    }
    char address[16];
    ip4addr_ntoa_r(netif_ip4_addr(netif_default), address, sizeof(address));
    cmcp_transport_t *transport = cmcp_transport_http_listen(address, 8765);
    if (!transport) {
        DbgPrint("CMCP_SMOKE_FAILURE transport\n");
        cmcp_server_free(server);
        return 1;
    }
    DbgPrint("CMCP_SMOKE_READY %s\n", address);
    int result = cmcp_server_run(server, transport);
    cmcp_transport_close(transport);
    cmcp_server_free(server);
    return result == CMCP_OK ? 0 : 1;
}
