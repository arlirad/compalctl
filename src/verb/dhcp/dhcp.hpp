#pragma once

#include "config.hpp"

#include <string>
#include <vector>

int run_dhcp(const Config& config, const std::vector<std::string>& args, bool json);
