#pragma once

#include "core/settings.hpp"

#include <tuple>

namespace etu::divert {

struct RobloxTraffic {
    bool running = false;
    std::set<int> ports;
    std::set<std::string> servers;
};

inline constexpr const char* kNothing = "false";

inline bool IsCaught(bool blocked, bool fakeLag, bool lagged) {
    return blocked || (fakeLag && lagged);
}

inline bool ChangesFilter(const LagSwitchSettings& before, const LagSwitchSettings& after) {
    const auto parts = [](const LagSwitchSettings& settings) {
        return std::tie(settings.blockInbound, settings.blockOutbound, settings.fakeLag, settings.lagInbound,
            settings.lagOutbound, settings.robloxTraffic, settings.blockTcp);
    };
    return parts(before) != parts(after);
}

inline std::string AnyOf(const std::vector<std::string>& conditions) {
    std::string joined;
    for (const std::string& condition : conditions) {
        joined += (joined.empty() ? "" : " or ") + condition;
    }
    return "(" + joined + ")";
}

inline std::string PortFilter(const std::set<int>& ports, bool inbound, bool outbound) {
    const auto direction = [&ports](const std::string& name, const std::string& field) {
        std::vector<std::string> conditions;
        for (const int port : ports) {
            conditions.push_back(field + " == " + std::to_string(port));
        }
        return "(" + name + " and " + AnyOf(conditions) + ")";
    };
    std::vector<std::string> directions;
    if (outbound) {
        directions.push_back(direction("outbound", "udp.SrcPort"));
    }
    if (inbound) {
        directions.push_back(direction("inbound", "udp.DstPort"));
    }
    return AnyOf(directions);
}

inline std::string ServerFilter(const std::set<std::string>& servers) {
    std::vector<std::string> conditions;
    for (const std::string field : {"ip.SrcAddr", "ip.DstAddr"}) {
        conditions.push_back("(" + field + " >= 128.116.0.0 and " + field + " <= 128.116.255.255)");
        for (const std::string& server : servers) {
            conditions.push_back(field + " == " + server);
        }
    }
    return AnyOf(conditions);
}

inline std::string BuildFilter(const LagSwitchSettings& settings, const RobloxTraffic& roblox) {
    const bool inbound = IsCaught(settings.blockInbound, settings.fakeLag, settings.lagInbound);
    const bool outbound = IsCaught(settings.blockOutbound, settings.fakeLag, settings.lagOutbound);
    if ((!inbound && !outbound) || (settings.robloxTraffic && !roblox.running)) {
        return kNothing;
    }
    if (settings.robloxTraffic && !roblox.ports.empty()) {
        return PortFilter(roblox.ports, inbound, outbound);
    }
    std::string filter = settings.blockTcp ? "(udp or tcp)" : "udp";
    if (inbound != outbound) {
        filter += inbound ? " and inbound" : " and outbound";
    }
    if (settings.robloxTraffic) {
        filter += " and " + ServerFilter(roblox.servers);
    }
    return filter;
}

}