#include <lwip/sockets.h>
#include <nxdk/net.h>

int main(void)
{
    nx_net_parameters_t parameters = {0};
    if (nxNetInit(&parameters) != 0) {
        return 1;
    }
    int socket = lwip_socket(AF_INET, SOCK_DGRAM, 0);
    return socket < 0 || lwip_close(socket) != 0;
}
