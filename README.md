# compalctl

A small C++ command line client for Compal CH7465 family gateways using the
same XML API as the web panel.

## Configuration

Copy `config.example.yaml` to `~/.config/compalctl/config.yaml` and set:

```yaml
host: 192.168.0.1
scheme: http
password: your-admin-password
timeout_seconds: 30
```

The default path can be overridden with `--config PATH`.

## Commands

```text
compalctl dhcp static list
compalctl dhcp static add IP MAC
compalctl dhcp static delete IP MAC
```

`add` and `delete` validate IPv4 and MAC address syntax before sending the
request. The tool performs no changes for `list`.
