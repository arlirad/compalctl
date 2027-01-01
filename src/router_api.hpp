#pragma once

#include "config.hpp"

#include <curl/curl.h>

#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Reservation {
    std::string mac;
    std::string ip;
};

class RouterApi {
public:
    explicit RouterApi(const Config& config);
    ~RouterApi();
    RouterApi(const RouterApi&) = delete;

    void login();
    std::vector<Reservation> reservations();
    void change_reservation(std::string_view action, const std::string& ip, const std::string& mac);

private:
    static size_t append_body(char* data, size_t size, size_t count, void* user);
    static size_t capture_header(char* data, size_t size, size_t count, void* user);
    std::string request(const std::string& path,
                        const std::vector<std::pair<std::string, std::string>>& fields,
                        bool post);
    std::string token() const;

    Config config_;
    CURL* curl_;
    std::string session_token_;
    std::string sid_;
};
