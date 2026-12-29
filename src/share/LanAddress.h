#pragma once
#include <QHostAddress>
namespace cf {
// IPv4 address of this PC on the home network (Ethernet or Wi-Fi card with a gateway, not a virtual machine or a
// VPN); null when it is on none.
QHostAddress lanAddress();
} // namespace cf
