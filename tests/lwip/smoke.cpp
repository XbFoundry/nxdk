#include <gtest/gtest.h>

#include <lwip/sockets.h>
#include <nxdk/net.h>

TEST(LwipPackage, InitializesXboxNetworkingAndBindsUdpSocket)
{
    nx_net_parameters_t parameters{};
    parameters.ipv4_mode = NX_NET_STATIC;
    parameters.ipv4_ip = PP_HTONL(LWIP_MAKEU32(10, 0, 2, 15));
    parameters.ipv4_netmask = PP_HTONL(LWIP_MAKEU32(255, 255, 255, 0));
    ASSERT_EQ(nxNetInit(&parameters), 0);

    const int socket = lwip_socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_GE(socket, 0);

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = parameters.ipv4_ip;
    const int bind_result = lwip_bind(socket, reinterpret_cast<const sockaddr *>(&address), sizeof(address));

    socklen_t length = sizeof(address);
    const int name_result = lwip_getsockname(socket, reinterpret_cast<sockaddr *>(&address), &length);
    EXPECT_EQ(lwip_close(socket), 0);
    ASSERT_EQ(bind_result, 0);
    ASSERT_EQ(name_result, 0);
    EXPECT_EQ(address.sin_addr.s_addr, parameters.ipv4_ip);
    EXPECT_NE(address.sin_port, 0);
}
