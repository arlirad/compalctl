#include "verb/router.hpp"

#include "json.hpp"
#include "router_api.hpp"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <stdexcept>

namespace {
    bool enabled(const std::string& value) {
        std::string normalized = value;

        std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                       [](unsigned char character) {
                           return static_cast<char>(std::tolower(character));
                       });

        return normalized == "1" || normalized == "true" || normalized == "enabled" ||
               normalized == "on" || normalized == "allowed";
    }

    void print_status(const RouterStatus& status, bool json) {
        if (json) {
            std::cout << "{\"firmware\":" << json_quote(status.firmware)
                      << ",\"uptime\":" << json_quote(status.uptime)
                      << ",\"network_access\":" << json_quote(status.network_access)
                      << ",\"docsis_mode\":" << json_quote(status.docsis_mode)
                      << ",\"wan\":{\"ipv4\":" << json_quote(status.wan_ipv4)
                      << ",\"gateway\":" << json_quote(status.gateway)
                      << ",\"mac\":" << json_quote(status.wan_mac)
                      << "},\"downstream\":[";

            for (size_t index = 0; index < status.downstream.size(); ++index) {
                if (index)
                    std::cout << ',';

                const auto& channel = status.downstream[index];

                std::cout << "{\"frequency\":" << json_quote(channel.frequency)
                          << ",\"power\":" << json_quote(channel.power)
                          << ",\"modulation\":" << json_quote(channel.modulation)
                          << ",\"channel_id\":" << json_quote(channel.channel_id) << '}';
            }

            std::cout << "],\"upstream\":[";

            for (size_t index = 0; index < status.upstream.size(); ++index) {
                if (index)
                    std::cout << ',';

                const auto& channel = status.upstream[index];

                std::cout << "{\"frequency\":" << json_quote(channel.frequency)
                          << ",\"power\":" << json_quote(channel.power)
                          << ",\"modulation\":" << json_quote(channel.modulation)
                          << ",\"channel_id\":" << json_quote(channel.channel_id) << '}';
            }

            std::cout << "]}\n";

            return;
        }

        std::cout << "firmware: " << status.firmware << '\n'
                  << "uptime: " << status.uptime << '\n'
                  << "network_access: " << status.network_access << '\n'
                  << "docsis_mode: " << status.docsis_mode << '\n'
                  << "wan.ipv4: " << status.wan_ipv4 << '\n'
                  << "wan.gateway: " << status.gateway << '\n'
                  << "wan.mac: " << status.wan_mac << '\n';

        for (const auto& channel : status.downstream) {
            std::cout << "downstream: " << channel.frequency << '\t' << channel.power
                      << '\t' << channel.modulation << '\t' << channel.channel_id << '\n';
        }

        for (const auto& channel : status.upstream) {
            std::cout << "upstream: " << channel.frequency << '\t' << channel.power
                      << '\t' << channel.modulation << '\t' << channel.channel_id << '\n';
        }
    }

    void print_health(const RouterStatus& status, const WirelessStatus& wireless,
                      size_t client_count, bool json) {
        const bool network_ok = enabled(status.network_access);
        const bool wireless_ok =
            enabled(wireless.enabled_2g) || enabled(wireless.enabled_5g);
        const bool signal_ok = !status.downstream.empty() && !status.upstream.empty();
        const bool healthy   = network_ok && wireless_ok && signal_ok;

        if (json) {
            std::cout << "{\"status\":" << json_quote(healthy ? "ok" : "degraded")
                      << ",\"firmware\":" << json_quote(status.firmware)
                      << ",\"uptime\":" << json_quote(status.uptime)
                      << ",\"network_access\":" << json_quote(status.network_access)
                      << ",\"docsis_mode\":" << json_quote(status.docsis_mode)
                      << ",\"wan\":{\"ipv4\":" << json_quote(status.wan_ipv4)
                      << ",\"gateway\":" << json_quote(status.gateway)
                      << ",\"mac\":" << json_quote(status.wan_mac)
                      << "},\"wireless\":{\"2.4GHz\":{\"enabled\":"
                      << json_quote(wireless.enabled_2g)
                      << ",\"ssid\":" << json_quote(wireless.ssid_2g)
                      << "},\"5GHz\":{\"enabled\":" << json_quote(wireless.enabled_5g)
                      << ",\"ssid\":" << json_quote(wireless.ssid_5g)
                      << "}},\"clients\":" << client_count
                      << ",\"signals\":{\"downstream_channels\":"
                      << status.downstream.size()
                      << ",\"upstream_channels\":" << status.upstream.size() << "}}\n";

            return;
        }

        std::cout << "status: " << (healthy ? "ok" : "degraded") << '\n'
                  << "firmware: " << status.firmware << '\n'
                  << "uptime: " << status.uptime << '\n'
                  << "network_access: " << status.network_access << '\n'
                  << "docsis_mode: " << status.docsis_mode << '\n'
                  << "wan.ipv4: " << status.wan_ipv4 << '\n'
                  << "wan.gateway: " << status.gateway << '\n'
                  << "wan.mac: " << status.wan_mac << '\n'
                  << "2.4GHz.enabled: " << wireless.enabled_2g << '\n'
                  << "2.4GHz.ssid: " << wireless.ssid_2g << '\n'
                  << "5GHz.enabled: " << wireless.enabled_5g << '\n'
                  << "5GHz.ssid: " << wireless.ssid_5g << '\n'
                  << "clients: " << client_count << '\n'
                  << "downstream_channels: " << status.downstream.size() << '\n'
                  << "upstream_channels: " << status.upstream.size() << '\n';
    }
}

int run_router(const Config& config, const std::vector<std::string>& args, bool json) {
    if (args.size() != 1 || (args[0] != "status" && args[0] != "health"))
        throw std::runtime_error("usage: compalctl router status|health");

    RouterApi api(config);

    api.login();

    const RouterStatus status = api.router_status();

    if (args[0] == "status")
        print_status(status, json);
    else
        print_health(status, api.wireless_status(), api.clients().size(), json);

    return 0;
}
