#include <lwip/debug.h>
#include <lwip/tcpip.h>
#include <hal/video.h>
#include <hal/debug.h>
#include <nxdk/net.h>
#include <windows.h>

#define DEBUGGING        0

#include "httpserver.h"
#include "../quit.h"

extern struct netif *g_pnetif;

static DWORD WINAPI run_server(void *unused)
{
    (void)unused;
    if (nxNetInit(NULL) != 0) {
        debugPrint("Could not initialize networking.\n");
        return 1;
    }

    debugPrint("\n");
    debugPrint("IP address.. %s\n", ip4addr_ntoa(netif_ip4_addr(g_pnetif)));
    debugPrint("Mask........ %s\n", ip4addr_ntoa(netif_ip4_netmask(g_pnetif)));
    debugPrint("Gateway..... %s\n", ip4addr_ntoa(netif_ip4_gw(g_pnetif)));
    debugPrint("\n");

    http_server_netconn_init();
    return 0;
}

int main(void)
{
    XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);
    int result = sampleRunWithQuit(run_server);
    if (result != 0) {
        return result;
    }
    while (1) {
        NtYieldExecution();
    }
    return 0;
}
