#pragma once

#include "aemu/base/async/AsyncSocketServer.h"
#include "aemu/base/sockets/ScopedSocket.h"
#include "aemu/base/sockets/SocketUtils.h"

namespace android {
namespace emulation {

inline base::AsyncSocketServer::LoopbackMode emulatorLoopbackMode() {
    using Server = base::AsyncSocketServer;
    // A busy port on one enabled loopback must not split a device between
    // two processes. Check which families can listen using OS-assigned ports.
    static const bool ipv4 = base::ScopedSocket(base::socketTcp4LoopbackServer(0)).valid();
    static const bool ipv6 = base::ScopedSocket(base::socketTcp6LoopbackServer(0)).valid();
    return static_cast<Server::LoopbackMode>((ipv4 ? Server::kIPv4 : 0) |
                                             (ipv6 ? Server::kIPv6 : 0));
}

}  // namespace emulation
}  // namespace android
