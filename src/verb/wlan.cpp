#include "verb/wlan.hpp"

#include "json.hpp"
#include "router_api.hpp"

#include <iostream>
#include <stdexcept>

namespace {
    void print_status(const WirelessStatus& status, bool json) {
        if (json) {
            std::cout << "{\"band_mode\":" << json_quote(status.band_mode)
                      << ",\"model\":" << json_quote(status.model)
                      << ",\"2.4GHz\":{\"enabled\":" << json_quote(status.enabled_2g)
                      << ",\"ssid\":" << json_quote(status.ssid_2g)
                      << ",\"channel\":" << json_quote(status.channel_2g)
                      << ",\"bandwidth\":" << json_quote(status.bandwidth_2g)
                      << "},\"5GHz\":{\"enabled\":" << json_quote(status.enabled_5g)
                      << ",\"ssid\":" << json_quote(status.ssid_5g)
                      << ",\"channel\":" << json_quote(status.channel_5g)
                      << ",\"bandwidth\":" << json_quote(status.bandwidth_5g) << "}}\n";

            return;
        }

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

    void print_wps(const WpsStatus& status, bool json) {
        if (json) {
            std::cout << "{\"2.4GHz\":{\"enabled\":" << json_quote(status.enabled_2g)
                      << ",\"method\":" << json_quote(status.method_2g)
                      << "},\"5GHz\":{\"enabled\":" << json_quote(status.enabled_5g)
                      << ",\"method\":" << json_quote(status.method_5g)
                      << "},\"push_button\":{\"enabled\":"
                      << json_quote(status.enabled_pbc) << "}}\n";

            return;
        }

        std::cout << "2.4GHz.enabled: " << status.enabled_2g << '\n'
                  << "5GHz.enabled: " << status.enabled_5g << '\n'
                  << "push_button.enabled: " << status.enabled_pbc << '\n'
                  << "2.4GHz.method: " << status.method_2g << '\n'
                  << "5GHz.method: " << status.method_5g << '\n';
    }

    void print_security(const WirelessSecurity& security, bool show_passwords,
                        bool json) {
        if (json) {
            std::cout
                << "{\"2.4GHz\":{\"password\":"
                << json_quote(show_passwords
                                  ? security.password_2g
                                  : (security.password_2g.empty() ? "unset" : "set"))
                << "},\"5GHz\":{\"password\":"
                << json_quote(show_passwords
                                  ? security.password_5g
                                  : (security.password_5g.empty() ? "unset" : "set"))
                << "}}\n";

            return;
        }

        std::cout << "2.4GHz.password: "
                  << (show_passwords ? security.password_2g
                                     : (security.password_2g.empty() ? "unset" : "set"))
                  << '\n'
                  << "5GHz.password: "
                  << (show_passwords ? security.password_5g
                                     : (security.password_5g.empty() ? "unset" : "set"))
                  << '\n';
    }

    void print_guest(const GuestNetwork& guest, bool json) {
        if (json) {
            std::cout << "{\"enabled\":" << json_quote(guest.enabled)
                      << ",\"ssid\":" << json_quote(guest.ssid) << ",\"password\":"
                      << json_quote(guest.password.empty() ? "unset" : "set") << "}\n";

            return;
        }

        std::cout << "enabled: " << guest.enabled << '\n'
                  << "ssid: " << guest.ssid << '\n'
                  << "password: " << (guest.password.empty() ? "unset" : "set") << '\n';
    }

    void print_clients(const std::vector<Client>& clients, bool json) {
        if (json) {
            std::cout << '[';

            for (size_t index = 0; index < clients.size(); ++index) {
                if (index)
                    std::cout << ',';

                const auto& client = clients[index];

                std::cout << "{\"ipv4\":" << json_quote(client.ipv4)
                          << ",\"mac\":" << json_quote(client.mac)
                          << ",\"interface\":" << json_quote(client.interface)
                          << ",\"hostname\":" << json_quote(client.hostname) << '}';
            }

            std::cout << "]\n";

            return;
        }

        for (const auto& client : clients) {
            std::cout << client.ipv4 << '\t' << client.mac << '\t'
                      << client.interface << '\t' << client.hostname << '\n';
        }
    }
}

int run_wlan(const Config& config, const std::vector<std::string>& args, bool json) {
    if (args.empty() || args[0] == "status") {
        if (args.size() > 1)
            throw std::runtime_error("wlan status takes no arguments");

        RouterApi api(config);

        api.login();
        print_status(api.wireless_status(), json);

        return 0;
    }

    if (args[0] == "security") {
        if (args.size() == 2 && (args[1] == "status" || args[1] == "show-passwords")) {
            RouterApi api(config);

            api.login();
            print_security(api.wireless_security(), args[1] == "show-passwords", json);

            return 0;
        }

        if (args.size() == 4 && args[1] == "set-password") {
            RouterApi api(config);

            api.login();
            api.set_wireless_password(args[2], args[3]);

            if (json)
                std::cout << "{\"ok\":true,\"action\":\"set-password\"}\n";

            return 0;
        }

        throw std::runtime_error("usage: compalctl wlan security "
                                 "status|show-passwords|set-password BAND PASSWORD");
    }

    if (args[0] == "guest") {
        RouterApi api(config);

        api.login();

        if (args.size() == 2 && args[1] == "status") {
            print_guest(api.guest_network(), json);

            return 0;
        }

        if (args.size() == 2 && (args[1] == "enable" || args[1] == "disable")) {
            api.set_guest_network(args[1]);

            if (json)
                std::cout << "{\"ok\":true,\"action\":" << json_quote(args[1]) << "}\n";

            return 0;
        }

        if (args.size() == 3 && args[1] == "set-password") {
            api.set_guest_network(args[1], args[2]);

            if (json)
                std::cout << "{\"ok\":true,\"action\":\"set-password\"}\n";

            return 0;
        }

        throw std::runtime_error(
            "usage: compalctl wlan guest status|enable|disable|set-password PASSWORD");
    }

    if (args[0] == "clients" ||
        (args[0] == "client" && args.size() == 2 && args[1] == "list")) {
        RouterApi api(config);

        api.login();
        print_clients(api.clients(), json);

        return 0;
    }

    if (args[0] != "wps" || args.size() != 2)
        throw std::runtime_error(
            "usage: compalctl wlan status|security ...|guest ...|clients|wps ...");

    RouterApi api(config);

    api.login();

    if (args[1] == "status") {
        print_wps(api.wps_status(), json);
    }
    else if (args[1] == "enable" || args[1] == "disable") {
        api.set_wps(args[1] == "enable");

        if (json)
            std::cout << "{\"ok\":true,\"action\":" << json_quote(args[1]) << "}\n";
    }
    else {
        throw std::runtime_error("unknown WPS command: " + args[1]);
    }

    return 0;
}
