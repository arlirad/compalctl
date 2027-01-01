#pragma once

#include "config.hpp"

#include <string>
#include <vector>

int run_router(const Config& config, const std::vector<std::string>& args, bool json);
