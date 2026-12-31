#pragma once

#include <boost/asio.hpp>
#include <iostream>
#include <vector>
#include <algorithm>

#ifdef _WIN32
    #include <winsock2.h>
    #include <iphlpapi.h>
    #pragma comment(lib, "iphlpapi.lib")
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <ifaddrs.h>
    #include <net/if.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
#endif


struct WorkWithIp {
                                                   // ip                       broadcast
    using IpAndBroadcastType = std::pair<boost::asio::ip::address_v4, boost::asio::ip::address_v4>;

    static std::string to_string(const IpAndBroadcastType& p) {
        return 
          "ip:" + p.first.to_string() + " => broadcast:" + p.second.to_string();
    }

    static unsigned short mask_to_prefix_len(uint32_t mask) {
        unsigned short len = 0;
        while (mask & 0x80000000u) {
            ++len;
            mask <<= 1;
        }
        return len;
    }
                                              
    static std::vector<IpAndBroadcastType> get_broadcast_addresses() {
        std::vector<IpAndBroadcastType> broadcasts;
  
#ifdef _WIN32
        ULONG outBufLen = 0;
        ULONG flags = GAA_FLAG_INCLUDE_PREFIX;

        // get the size for buffer
        DWORD ret = GetAdaptersAddresses(AF_INET, flags, nullptr, nullptr, &outBufLen);
        if (ret != ERROR_BUFFER_OVERFLOW) {
            return broadcasts;
        }

        std::vector<BYTE> buffer(outBufLen);
        auto pAddresses = reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data());

        ret = GetAdaptersAddresses(AF_INET, flags, nullptr, pAddresses, &outBufLen);
        if (ret != NO_ERROR) {
            return broadcasts;
        }

        for (auto pCurr = pAddresses; pCurr != nullptr; pCurr = pCurr->Next) {
            // keep only active broadcast-interfaces, not loopback
            if (pCurr->OperStatus != IfOperStatusUp ||
                pCurr->IfType == IF_TYPE_SOFTWARE_LOOPBACK) {
                continue;
            }

            for (auto pUnicast = pCurr->FirstUnicastAddress;
                pUnicast != nullptr;
                pUnicast = pUnicast->Next) {

                if (!pUnicast->Address.lpSockaddr) continue;
                if (pUnicast->Address.lpSockaddr->sa_family != AF_INET) continue;

                unsigned short prefix_len = pUnicast->OnLinkPrefixLength;
                // it can be sometime on some adapters and os OnLine Prefix Length equal 0
                if (prefix_len == 0 || prefix_len > 32) continue;

                auto* sa_in = reinterpret_cast<sockaddr_in*>(pUnicast->Address.lpSockaddr);
                boost::asio::ip::address_v4 addr(ntohl(sa_in->sin_addr.s_addr));

                auto net = boost::asio::ip::make_network_v4(addr, prefix_len);
                broadcasts.push_back(std::pair(net.address(), net.broadcast()));
            }
        }
#else
        struct ifaddrs* ifaddr = nullptr;
        if (getifaddrs(&ifaddr) == -1) {
            return broadcasts;
        }

        for (struct ifaddrs* ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
            if (!ifa->ifa_addr || !ifa->ifa_netmask) continue;
            if (ifa->ifa_addr->sa_family != AF_INET) continue;

            // keep only active broadcast-interfaces, not loopback
            if (!(ifa->ifa_flags & IFF_UP)) continue;
            if (ifa->ifa_flags & IFF_LOOPBACK) continue;
            if (!(ifa->ifa_flags & IFF_BROADCAST)) continue;

            auto* sa_addr = reinterpret_cast<sockaddr_in*>(ifa->ifa_addr);
            auto* sa_mask = reinterpret_cast<sockaddr_in*>(ifa->ifa_netmask);

            boost::asio::ip::address_v4 addr(ntohl(sa_addr->sin_addr.s_addr));
            uint32_t mask = ntohl(sa_mask->sin_addr.s_addr);
            unsigned short prefix_len = mask_to_prefix_len(mask);

            if (prefix_len == 0 || prefix_len > 32) continue;

            try {
                auto net = boost::asio::ip::make_network_v4(addr, prefix_len);
                broadcasts.push_back(net.broadcast());
            }
            catch (const std::exception& e) {
                std::cerr << "make_network_v4 failed for "
                    << addr.to_string() << "/" << prefix_len
                    << ": " << e.what() << '\n';
            }
        }
        freeifaddrs(ifaddr);
#endif
        // to remove the same ip
        std::sort(broadcasts.begin(), broadcasts.end(),
            [](const IpAndBroadcastType& a, const IpAndBroadcastType& b) {
                return a.second.to_uint() < b.second.to_uint();
            });
        broadcasts.erase(
            std::unique(broadcasts.begin(), broadcasts.end(),
                [](const IpAndBroadcastType& a, const IpAndBroadcastType& b) {
                    return a == b;
                }),
            broadcasts.end());

        return broadcasts;
    }  
};