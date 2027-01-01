#pragma once

#include "config.hpp"

#include <string>
#include <vector>

int run_wlan(const Config& config, const std::vector<std::string>& args, bool json);
