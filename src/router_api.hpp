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

struct WirelessStatus {
    std::string band_mode;
    std::string model;
    std::string ssid_2g;
    std::string ssid_5g;
    std::string enabled_2g;
    std::string enabled_5g;
    std::string channel_2g;
    std::string channel_5g;
    std::string bandwidth_2g;
    std::string bandwidth_5g;
    std::string transmission_mode_2g;
    std::string transmission_mode_5g;
};

struct WirelessSecurity {
    std::string password_2g;
    std::string password_5g;
};

struct GuestNetwork {
    std::string enabled;
    std::string ssid;
    std::string hidden;
    std::string rekey;
    std::string security;
    std::string password;
    std::string wpa_algorithm;
};

struct Client {
    std::string hostname;
    std::string mac;
    std::string ipv4;
    std::string ipv6;
    std::string interface;
};

struct SignalChannel {
    std::string frequency;
    std::string power;
    std::string modulation;
    std::string channel_id;
};

struct RouterStatus {
    std::string                firmware;
    std::string                uptime;
    std::string                network_access;
    std::string                docsis_mode;
    std::string                wan_ipv4;
    std::string                gateway;
    std::string                wan_mac;
    std::vector<SignalChannel> downstream;
    std::vector<SignalChannel> upstream;
};

struct WpsStatus {
    std::string enabled_2g;
    std::string enabled_5g;
    std::string enabled_pbc;
    std::string method_2g;
    std::string method_5g;
};

class RouterApi {
    public:
    explicit RouterApi(const Config& config);
    ~RouterApi();
    RouterApi(const RouterApi&) = delete;

    void                     login();
    std::vector<Reservation> reservations();
    WirelessStatus           wireless_status();
    WirelessSecurity         wireless_security();
    GuestNetwork             guest_network();
    std::vector<Client>      clients();
    RouterStatus             router_status();
    void                     reboot();
    WpsStatus                wps_status();
    void                     set_wps(bool enabled);
    void set_wireless_password(const std::string& band, const std::string& password);
    void set_guest_network(const std::string& action, const std::string& password = {});
    void change_reservation(std::string_view action, const std::string& ip,
                            const std::string& mac);

    private:
    static size_t append_body(char* data, size_t size, size_t count, void* user);
    static size_t capture_header(char* data, size_t size, size_t count, void* user);
    std::string   request(const std::string&                                      path,
                          const std::vector<std::pair<std::string, std::string>>& fields,
                          bool                                                    post);
    std::string   token() const;

    Config      config_;
    CURL*       curl_;
    std::string session_token_;
    std::string sid_;
};
