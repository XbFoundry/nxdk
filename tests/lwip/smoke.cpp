#include <array>
#include <gtest/gtest.h>
#include <lwip/apps/mdns.h>
#include <lwip/igmp.h>
#include <lwip/sockets.h>
#include <lwip/tcpip.h>
#include <nxdk/net.h>
#include <xboxkrnl/xboxkrnl.h>

namespace {

  constexpr u32_t LOCAL_ADDRESS = PP_HTONL(LWIP_MAKEU32(10, 0, 2, 15));

  class LwipPackage: public testing::Test {
  public:
    static void SetUpTestSuite() {
      nx_net_parameters_t parameters {};
      parameters.ipv4_mode = NX_NET_STATIC;
      parameters.ipv4_ip = LOCAL_ADDRESS;
      parameters.ipv4_netmask = PP_HTONL(LWIP_MAKEU32(255, 255, 255, 0));
      ASSERT_EQ(nxNetInit(&parameters), 0);
    }
  };

  TEST_F(LwipPackage, InitializesXboxNetworkingAndBindsUdpSocket) {
    const int socket = lwip_socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_GE(socket, 0);

    sockaddr_in address {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = LOCAL_ADDRESS;
    const int bind_result = lwip_bind(socket, reinterpret_cast<const sockaddr *>(&address), sizeof(address));

    socklen_t length = sizeof(address);
    const int name_result = lwip_getsockname(socket, reinterpret_cast<sockaddr *>(&address), &length);
    EXPECT_EQ(lwip_close(socket), 0);
    ASSERT_EQ(bind_result, 0);
    ASSERT_EQ(name_result, 0);
    EXPECT_EQ(address.sin_addr.s_addr, LOCAL_ADDRESS);
    EXPECT_NE(address.sin_port, 0);
  }

  TEST_F(LwipPackage, ConfiguresSocketReceiveOptions) {
    const int socket = lwip_socket(AF_INET, SOCK_DGRAM, 0);
    ASSERT_GE(socket, 0);

    const timeval timeout {0, 200000};
    EXPECT_EQ(lwip_setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)), 0);
    timeval actual_timeout {};
    socklen_t length = sizeof(actual_timeout);
    EXPECT_EQ(lwip_getsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, &actual_timeout, &length), 0);
    EXPECT_EQ(actual_timeout.tv_sec, timeout.tv_sec);
    EXPECT_EQ(actual_timeout.tv_usec, timeout.tv_usec);

    const int buffer = 65536;
    EXPECT_EQ(lwip_setsockopt(socket, SOL_SOCKET, SO_RCVBUF, &buffer, sizeof(buffer)), 0);
    int actual_buffer = 0;
    length = sizeof(actual_buffer);
    EXPECT_EQ(lwip_getsockopt(socket, SOL_SOCKET, SO_RCVBUF, &actual_buffer, &length), 0);
    EXPECT_EQ(actual_buffer, buffer);
    EXPECT_EQ(lwip_close(socket), 0);
  }

  TEST_F(LwipPackage, StartsMulticastDnsServiceDiscovery) {
    ASSERT_NE(netif_default, nullptr);
    LOCK_TCPIP_CORE();

    struct netif *network_interface = netif_default;
    EXPECT_EQ(network_interface->flags & (NETIF_FLAG_ETHERNET | NETIF_FLAG_IGMP), NETIF_FLAG_ETHERNET | NETIF_FLAG_IGMP);
    EXPECT_NE(netif_igmp_data(network_interface), nullptr);

    mdns_resp_init();
    const err_t added = mdns_resp_add_netif(network_interface, "xbdk-package-test");
    EXPECT_EQ(added, ERR_OK);
    if (added == ERR_OK) {
      u8_t search_id = 0;
      const err_t searched = mdns_search_service(nullptr, "_nvstream", DNSSD_PROTO_TCP, network_interface, [](mdns_answer *, const char *, int, int, void *) {
      },
                                                 nullptr,
                                                 &search_id);
      EXPECT_EQ(searched, ERR_OK);
      if (searched == ERR_OK) {
        mdns_search_stop(search_id);
      }
      mdns_resp_remove_netif(network_interface);
    }

    UNLOCK_TCPIP_CORE();
  }

  TEST_F(LwipPackage, BuffersNetworkMessagesInOrderAcrossMailboxWraparound) {
    sys_mbox_t mailbox {};
    ASSERT_EQ(sys_mbox_new(&mailbox, 0), ERR_OK);

    std::array<char, 255> messages {};
    for (int burst = 0; burst < 2; ++burst) {
      for (auto &message : messages) {
        ASSERT_EQ(sys_mbox_trypost(&mailbox, &message), ERR_OK);
      }
      EXPECT_EQ(sys_mbox_trypost(&mailbox, &messages[0]), ERR_MEM);
      for (auto &message : messages) {
        void *received = nullptr;
        ASSERT_EQ(sys_arch_mbox_tryfetch(&mailbox, &received), 0u);
        EXPECT_EQ(received, &message);
      }
      EXPECT_EQ(sys_arch_mbox_tryfetch(&mailbox, nullptr), SYS_MBOX_EMPTY);
    }

    sys_mbox_free(&mailbox);
  }

  TEST_F(LwipPackage, AppliesTheConfiguredTcpipThreadPriority) {
    struct PriorityProbe {
      KEVENT complete;
      LONG priority;
    } probe {};

    KeInitializeEvent(&probe.complete, SynchronizationEvent, FALSE);
    ASSERT_EQ(tcpip_callback([](void *context) {
                auto *result = static_cast<PriorityProbe *>(context);
                result->priority = KeQueryBasePriorityThread(KeGetCurrentThread());
                KeSetEvent(&result->complete, IO_NO_INCREMENT, FALSE);
              },
                             &probe),
              ERR_OK);
    ASSERT_EQ(KeWaitForSingleObject(&probe.complete, Executive, KernelMode, FALSE, nullptr), STATUS_SUCCESS);
    EXPECT_EQ(probe.priority, 2);
  }

}  // namespace
