#pragma once
#include "SSHManager.h"

namespace SSHTunnelManager {
// The callback owns the connected fd and must close it when it returns.
void run(SSHManager &ssh, unsigned port, std::stop_token stop, const std::function<void(int)> &client);
}
