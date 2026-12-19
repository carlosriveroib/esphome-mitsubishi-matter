#pragma once

#include "esphome/components/openthread/openthread.h"
#include "esphome/core/component.h"
#include <openthread/dns_client.h>
#include <openthread/ip6.h>
#include <openthread/srp_client.h>

namespace esphome::thread_srp_dns {

class ThreadSrpDns : public Component {
 public:
  void setup() override { this->set_interval(5000, update_dns_); }

 protected:
  static void update_dns_() {
    auto lock = openthread::InstanceLock::try_acquire(100);
    if (!lock)
      return;
    auto *instance = lock.get_instance();
    if (!otSrpClientIsRunning(instance))
      return;
    const auto *server = otSrpClientGetServerAddress(instance);
    if (!server || otIp6IsAddressUnspecified(&server->mAddress))
      return;
    auto config = *otDnsClientGetDefaultConfig(instance);
    if (!otIp6IsAddressEqual(&config.mServerSockAddr.mAddress, &server->mAddress)) {
      config.mServerSockAddr.mAddress = server->mAddress;
      otDnsClientSetDefaultConfig(instance, &config);
    }
  }
};

}  // namespace esphome::thread_srp_dns
