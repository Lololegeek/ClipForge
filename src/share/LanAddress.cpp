#include "LanAddress.h"
#include <QByteArray>
#include <QString>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
namespace cf {
QHostAddress lanAddress() {
    ULONG size = 32 * 1024;
    QByteArray buffer;
    ULONG status = ERROR_BUFFER_OVERFLOW;
    for (int tries = 0; tries < 3 && status == ERROR_BUFFER_OVERFLOW; ++tries) {
        buffer.resize(size);
        status = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
                                      nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES *>(buffer.data()), &size);
    }
    if (status != NO_ERROR)
        return {};
    QHostAddress best;
    ULONG cost = ~0ul;
    for (auto *a = reinterpret_cast<IP_ADAPTER_ADDRESSES *>(buffer.data()); a; a = a->Next) {
        if (a->OperStatus != IfOperStatusUp || (a->IfType != IF_TYPE_ETHERNET_CSMACD && a->IfType != IF_TYPE_IEEE80211) || !a->FirstGatewayAddress)
            continue;
        const QString name = QString::fromWCharArray(a->Description).toLower();
        bool virtualCard = false;
        for (const char *word : {"virtual", "vmware", "hyper-v", "tap-", "wireguard", "vpn", "tunnel"})
            virtualCard |= name.contains(QLatin1String(word));
        if (virtualCard)
            continue;
        for (auto *u = a->FirstUnicastAddress; u; u = u->Next) {
            const QHostAddress found(u->Address.lpSockaddr);
            if (found.protocol() == QAbstractSocket::IPv4Protocol && found.isPrivateUse() && a->Ipv4Metric < cost) {
                best = found;
                cost = a->Ipv4Metric;
            }
        }
    }
    return best;
}
} // namespace cf
