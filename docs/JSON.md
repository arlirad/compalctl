# JSON output

Pass `--json` to commands that read or change router state. The output shape
for each command is documented in
[`compalctl-output.schema.json`](compalctl-output.schema.json).

| Command | Schema shape |
| --- | --- |
| `router status` | `routerStatus` |
| `router health` | `routerHealth` |
| `wlan status` | `wlanStatus` |
| `wlan clients` | `clients` |
| `dhcp static list` | `reservations` |
| Mutation commands | `actionResult` |

String values are kept as returned by the router. This includes enabled state,
uptime, signal power, and network access values.
