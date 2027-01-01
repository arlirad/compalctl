#include "verb/reboot.hpp"

#include "router_api.hpp"

#include <iostream>

int run_reboot(const Config& config, bool json) {
    RouterApi api(config);

    api.login();
    api.reboot();

    if (json)
        std::cout << "{\"ok\":true,\"action\":\"reboot\"}\n";
    else
        std::cout << "reboot requested\n";

    return 0;
}
