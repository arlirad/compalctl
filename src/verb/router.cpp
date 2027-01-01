#include "verb/router.hpp"

#include "router_api.hpp"

#include <iostream>
#include <stdexcept>

namespace {
    void print_status(const RouterStatus& status) {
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

int run_router(const Config& config, const std::vector<std::string>& args) {
    if (args.size() != 1 || args[0] != "status")
        throw std::runtime_error("usage: compalctl router status");

    RouterApi api(config);

    api.login();
    print_status(api.router_status());

    return 0;
}
