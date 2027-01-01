# Overview

**compalctl** is a small C++ command line tool for managing Compal CH7465
family cable modem routers through their direct XML API. It is intended to
replace repetitive work in the web administration panel while keeping router
configuration in a local YAML file.


# Key Features

 - **Direct router API**: Talks to the modem's `getter.xml` and `setter.xml`
   endpoints through libcurl.
 - **DHCP reservations**: List, add, and delete static IPv4 to MAC mappings.
 - **Wireless status**: Inspect 2.4 GHz and 5 GHz state, SSIDs, channels, and bandwidth.
 - **Wireless security**: Check, display, or change the 2.4 GHz and 5 GHz Wi-Fi passwords.
 - **Guest Wi-Fi**: Inspect, enable, disable, or change the guest network password.
 - **Connected clients**: List attached clients with IPv4, MAC, interface, and hostname.
 - **Router status**: Show firmware, uptime, WAN state, and DOCSIS signal channels.
 - **Router health**: Summarize WAN, Wi-Fi, clients, and signal channel health.
 - **Immediate reboot**: Restart the modem through its management API.
 - **JSON output**: Add `--json` to read commands for machine readable output.
 - **Shell completion**: Bash and Zsh completions are included and installed by CMake.
 - **Version and safety flags**: Show the version and block mutations with `--read-only`.
 - **JSON schema**: Stable output shapes are documented in `docs/JSON.md`.
 - **Config validation**: Startup errors identify the invalid field and file.
 - **WPS control**: Inspect or enable and disable push button WPS.
 - **YAML configuration**: Stores the router host, scheme, password, and
   request timeout in a human readable file.
 - **Session handling**: Performs the router login and maintains its session
   token and SID for each command.
 - **Input validation**: Validates IPv4 and MAC address syntax before changing
   a reservation.
 - **Modular commands**: Each top level verb lives under `src/verb/` and can be
   extended independently.


# Project structure

The project keeps shared router and configuration code separate from command
verbs:

 - `src/main.cpp`: Global option parsing and top level command dispatch.
 - `src/config.*`: YAML configuration loading and default path handling.
 - `src/router_api.*`: HTTP, authentication, session, and Compal XML API code.
 - `src/validation.*`: IPv4 and MAC address validation helpers.
 - `src/verb/dhcp/`: DHCP commands and reservation operations.
 - `src/verb/wlan.*`: Wireless status and WPS commands.
 - `src/verb/router.*`: Router status and signal commands.


# Configuration example

compalctl defaults to `~/.config/compalctl/config.yaml`. Set
`XDG_CONFIG_HOME` to use another configuration root, or pass an explicit path
with `--config`.

```yaml
# ~/.config/compalctl/config.yaml
host: 192.168.0.1
scheme: http
password: your-router-password
timeout_seconds: 30
```

The repository includes the same template in `config.example.yaml`.


# Getting started

1. Prerequisites: C++20 compiler, CMake 3.20 or newer, libcurl, and yaml-cpp.
2. Configure and build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

3. Create the configuration file:

```bash
mkdir -p ~/.config/compalctl
cp config.example.yaml ~/.config/compalctl/config.yaml
$EDITOR ~/.config/compalctl/config.yaml
```

4. Run a command:

```bash
./build/compalctl dhcp static list
./build/compalctl dhcp static add 192.168.0.50 AA:BB:CC:DD:EE:FF
./build/compalctl dhcp static delete 192.168.0.50 AA:BB:CC:DD:EE:FF
./build/compalctl wlan status
./build/compalctl wlan security status
./build/compalctl wlan security show-passwords
./build/compalctl wlan security set-password 5g 'new-password'
./build/compalctl wlan guest status
./build/compalctl wlan clients
./build/compalctl wlan wps status
./build/compalctl router status
./build/compalctl router health
./build/compalctl --json router status
./build/compalctl --json router health
./build/compalctl reboot
./build/compalctl --version
./build/compalctl --read-only router status
```

Use an alternate configuration file with:

```bash
./build/compalctl --config ./router.yaml dhcp static list
```

## Installation and shell completion

Install the executable, example configuration, and completions with:

```bash
cmake -S . -B build
cmake --build build
sudo cmake --install build
```

The Bash completion is installed under
`share/bash-completion/completions/compalctl`, and the Zsh completion is
installed under `share/zsh/site-functions/_compalctl`.
The JSON schema and its command mapping are installed under
`share/compalctl/docs`.

For a local build without installation:

```bash
source completions/compalctl.bash
fpath=( "$PWD/completions" $fpath )
autoload -Uz compinit && compinit
```

## Astia cross-build

Against a sysroot assembled from `astia-packages` (libc, gcc/libstdc++, libcurl,
mbedtls and yaml-cpp), build the native shared-library-linked executable with:

```bash
ASTIA_SYSROOT=/path/to/astia-sysroot ASTIA_ARCH=x86_64 sh packaging/astia/build.sh
```

The result is `build/astia/compalctl`; the same script supports `aarch64`,
`armv7`, `i686` and `riscv64` when the corresponding sysroot and cross linker
are installed.


# Contributing

New router operations should be added as a verb module under `src/verb/`.
Shared HTTP and authentication behavior belongs in `router_api.*`; command
specific argument parsing belongs in the corresponding verb directory.
