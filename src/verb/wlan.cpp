#include "verb/wlan.hpp"

#include "router_api.hpp"

#include <iostream>
#include <stdexcept>

namespace {

    void print_status(const WirelessStatus& status) {
        std::cout << "band_mode: " << status.band_mode << '\n'
                  << "model: " << status.model << '\n'
                  << "2.4GHz.enabled: " << status.enabled_2g << '\n'
                  << "2.4GHz.ssid: " << status.ssid_2g << '\n'
                  << "2.4GHz.channel: " << status.channel_2g << '\n'
                  << "2.4GHz.bandwidth: " << status.bandwidth_2g << '\n'
                  << "2.4GHz.transmission_mode: " << status.transmission_mode_2g << '\n'
                  << "5GHz.enabled: " << status.enabled_5g << '\n'
                  << "5GHz.ssid: " << status.ssid_5g << '\n'
                  << "5GHz.channel: " << status.channel_5g << '\n'
                  << "5GHz.bandwidth: " << status.bandwidth_5g << '\n'
                  << "5GHz.transmission_mode: " << status.transmission_mode_5g << '\n';
    }

    void print_wps(const WpsStatus& status) {
        std::cout << "2.4GHz.enabled: " << status.enabled_2g << '\n'
                  << "5GHz.enabled: " << status.enabled_5g << '\n'
                  << "push_button.enabled: " << status.enabled_pbc << '\n'
                  << "2.4GHz.method: " << status.method_2g << '\n'
                  << "5GHz.method: " << status.method_5g << '\n';
    }

}

int run_wlan(const Config& config, const std::vector<std::string>& args) {
    if (args.empty() || args[0] == "status") {
        if (args.size() > 1)
            throw std::runtime_error("wlan status takes no arguments");
        RouterApi api(config);
        api.login();
        print_status(api.wireless_status());
        return 0;
    }

    if (args[0] != "wps" || args.size() != 2)
        throw std::runtime_error(
            "usage: compalctl wlan status|wps status|wps enable|wps disable");

    RouterApi api(config);
    api.login();
    if (args[1] == "status") {
        print_wps(api.wps_status());
    }
    else if (args[1] == "enable" || args[1] == "disable") {
        api.set_wps(args[1] == "enable");
    }
    else {
        throw std::runtime_error("unknown WPS command: " + args[1]);
    }
    return 0;
}
