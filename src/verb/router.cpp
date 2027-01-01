#include "verb/router.hpp"

#include "json.hpp"
#include "router_api.hpp"

#include <iostream>
#include <stdexcept>

namespace {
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
}

int run_router(const Config& config, const std::vector<std::string>& args, bool json) {
    if (args.size() != 1 || args[0] != "status")
        throw std::runtime_error("usage: compalctl router status");

    RouterApi api(config);

    api.login();
    print_status(api.router_status(), json);

    return 0;
}
