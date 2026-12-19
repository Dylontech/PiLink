#pragma once
#include "DisplayBuffer.h"
#include <functional>
#include <stop_token>

namespace VNCClient {
void run(int fd, DisplayBuffer &display, std::stop_token stop, const std::function<void()> &connected);
}
