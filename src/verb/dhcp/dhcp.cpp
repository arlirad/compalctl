#include "verb/dhcp/dhcp.hpp"

#include "json.hpp"
#include "router_api.hpp"
#include "validation.hpp"

#include <iostream>
#include <stdexcept>

int run_dhcp(const Config& config, const std::vector<std::string>& args, bool json) {
    if (args.size() < 2 || args[0] != "static")
        throw std::runtime_error("usage: compalctl dhcp static list|add|delete [IP MAC]");

    const std::string command = args[1];

    if (command != "list" && command != "add" && command != "delete")
        throw std::runtime_error("unknown DHCP static command: " + command);

    if (command == "list" && args.size() != 2)
        throw std::runtime_error("list takes no arguments");

    if ((command == "add" || command == "delete") && args.size() != 4)
        throw std::runtime_error(command + " requires IP and MAC");

    RouterApi api(config);

    api.login();

    if (command == "list") {
        const auto reservations = api.reservations();

        if (json) {
            std::cout << '[';

            for (size_t index = 0; index < reservations.size(); ++index) {
                if (index)
                    std::cout << ',';

                std::cout << "{\"ip\":" << json_quote(reservations[index].ip)
                          << ",\"mac\":" << json_quote(reservations[index].mac) << '}';
            }

            std::cout << "]\n";
        }
        else {
            for (const auto& reservation : reservations) {
                std::cout << reservation.ip << '\t' << reservation.mac << '\n';
            }
        }

        return 0;
    }

    if (!valid_ipv4(args[2]))
        throw std::runtime_error("invalid IPv4 address: " + args[2]);

    if (!valid_mac(args[3]))
        throw std::runtime_error("invalid MAC address: " + args[3]);

    api.change_reservation(command == "add" ? "ADD" : "DEL", args[2], args[3]);

    if (json)
        std::cout << "{\"ok\":true,\"action\":" << json_quote(command) << "}\n";

    return 0;
}
