# Remote access via VPN

[🇩🇪 Deutsch](REMOTE_ACCESS.md) | 🇬🇧 English

With this guide Home Assistant at home reaches the ESP in the campervan, wherever the vehicle is. The ESP sets up a VPN tunnel to the router at home itself. This is done by the ESPHome component `wireguard`. Nothing changes in the code of `truma_inetbox`, everything is in the YAML.

## Do I need this?

The tunnel only makes sense if the ESP's counterpart is at home: Home Assistant (with the API) or the MQTT broker (with MQTT). The ESP in the vehicle is then on the internet through the mobile router (LTE) and cannot reach the home network without the tunnel.

You do not need it in these cases:

- Home Assistant or the broker run in the vehicle. ESP and counterpart are then on the same network.
- The broker is on the internet, for example with an MQTT provider or on a rented server. The ESP then connects there directly.
- The router in the vehicle connects its network to home itself, for example with its own VPN tunnel or through Tailscale (or a self-hosted Headscale) with a shared subnet (subnet router). Home Assistant then reaches all devices behind it, with nothing to do on the ESP. Home Assistant needs access to that network itself, with Tailscale for example through the add-on.

## Requirements

| What | Why |
|---|---|
| VPN server (WireGuard) at home | Many routers have one built in, the Fritzbox for example from FRITZ!OS 7.50. |
| Public IPv4 address at home | The ESP has to reach the router from outside. With DS-Lite (reachable from outside only via IPv6) this usually does not work, because the component only supports IPv4. Whether you have DS-Lite is shown in your router's overview or in your contract. |
| DDNS name | The address at home changes, for example with the daily forced reconnect. A DDNS name (MyFRITZ!, ipv64, DuckDNS …) always points to the current address. |
| Different networks at home and in the vehicle | If both routers use the same network, for example both `192.168.1.x`, the ESP cannot find the home network. Move one of the two routers to another network. |
| ESPHome 2026.12.2 or newer | as for the examples |

## Step 1: Create an access on the router

Create a new VPN access for a single device on the router. How to do that is in your router's manual. At the end the router offers a configuration file, usually ending in `.conf`. Save it, it looks roughly like this:

```ini
[Interface]
PrivateKey = <secret key of the ESP>
Address = 192.168.178.201/24
DNS = 192.168.178.1

[Peer]
PublicKey = <public key of the router>
PresharedKey = <secret additional key>
AllowedIPs = 192.168.178.0/24
Endpoint = myname.example.net:51820
PersistentKeepalive = 25
```

The file contains secret keys. Do not pass it on and do not upload it anywhere.

Some servers do not create a file but ask for the device's public key instead. Then create a key pair, for example with `wg genkey | tee private.key | wg pubkey`. The public key goes into the server, the private one into `secrets.yaml`.

## Step 2: Transfer the values into the YAML

The keys go into `secrets.yaml`:

```yaml
wg_private_key: "…"        # [Interface] PrivateKey
wg_peer_public_key: "…"    # [Peer] PublicKey
wg_preshared_key: "…"      # [Peer] PresharedKey, only if there is one
```

This is how the lines of the `.conf` map to the YAML entries:

| Line in the `.conf` | Entry in the YAML | Note |
|---|---|---|
| `[Interface] PrivateKey` | `private_key` | via `secrets.yaml` |
| `[Interface] Address` | `address` and `netmask` | in `address` only the IPv4 without `/24`, leave out an IPv6, for `netmask` see below |
| `[Interface] DNS` | none | not needed |
| `[Interface] MTU` | none | cannot be set, fixed at 1420 |
| `[Peer] PublicKey` | `peer_public_key` | via `secrets.yaml` |
| `[Peer] PresharedKey` | `peer_preshared_key` | delete the line if there is none |
| `[Peer] AllowedIPs` | `peer_allowed_ips` | only the home network, leave out `0.0.0.0/0` and IPv6 entries such as `::/0` |
| `[Peer] Endpoint` | `peer_endpoint` and `peer_port` | name before the colon, number after it |
| `[Peer] PersistentKeepalive` | `peer_persistent_keepalive` | `25s` |

Put this block at the end of the YAML and replace the example values with yours:

```yaml
wireguard:
  time_id: sntp_time
  address: 192.168.178.201                      # [Interface] Address, without /24
  netmask: 255.255.255.0                        # see "The right netmask"
  private_key: !secret wg_private_key
  peer_endpoint: myname.example.net             # [Peer] Endpoint, part before the ":"
  peer_port: 51820                              # [Peer] Endpoint, number after the ":"
  peer_public_key: !secret wg_peer_public_key
  peer_preshared_key: !secret wg_preshared_key  # delete the line if there is none
  peer_allowed_ips:
    - 192.168.178.0/24                          # home network, not 0.0.0.0/0
  peer_persistent_keepalive: 25s                # keeps the tunnel open on mobile data
  reboot_timeout: 0s                            # the control keeps running without a tunnel
  update_interval: 2s                           # needed for DDNS with a short TTL
```

Depending on the example, the `time:` and `api:` sections get one more entry. Do not create existing sections a second time, ESPHome reports an error otherwise.

Under `time:` a second time source is added. The tunnel needs the time before it is up, but the time from Home Assistant would only come through the tunnel. The heater MQTT examples already have `sntp_time`, so this step is not needed there. The cooler examples have no `time:` section at all, create it there with the `sntp` entry.

```yaml
time:
  - platform: homeassistant      # already there
    id: homeassistant_time
    # …
  - platform: sntp               # new
    id: sntp_time
    timezone: Europe/Berlin
```

`api:` needs `reboot_timeout: 0s`, this applies to the API examples only. Since 1.1.4 they already contain the line. Without it the ESP reboots when no Home Assistant has connected for 15 minutes. With Home Assistant at home that happens on every longer dead spot. The MQTT examples already have `reboot_timeout: 0s` under `mqtt:`.

```yaml
api:
  encryption:                    # already there
    key: !secret api_encryption_key
  reboot_timeout: 0s             # add it to older examples
```

### The right netmask

The ESP only sends connections through the tunnel whose destination is in the network made of `address` and `netmask`. `peer_allowed_ips` does not control this, it only filters. With the default `255.255.255.255` Home Assistant still reaches the ESP over the API. MQTT however bypasses the tunnel, because the ESP itself calls the broker.

If the tunnel IP is in the home network, as with the Fritzbox (for example `192.168.178.201` with home network `192.168.178.x`), use `netmask: 255.255.255.0`.

If the tunnel IP is in a network of its own, the mask has to cover both networks. For `192.168.179.2` and home network `192.168.178.x`, `255.255.254.0` fits, for example. The mask must not include the network in the vehicle, though. With completely different networks such as `10.6.0.x` and `192.168.178.x` there is no fitting mask. Then only the API works through the tunnel, MQTT does not. The simplest setup is a router that assigns the tunnel IP from the home network. Some routers additionally need proxy ARP on the home network for this, otherwise Home Assistant cannot find the ESP.

### What the settings do

`peer_persistent_keepalive: 25s` sends a small packet every 25 seconds. Without it the mobile router closes the connection after a short time. Home Assistant then no longer gets through to the ESP. Together with the key exchange every two minutes, the tunnel uses an estimated 10 to 15 MB a month without payload, plus the values themselves.

`reboot_timeout: 0s` matters, for `wireguard:` and for `api:`. The default is 15 minutes in both places, after which the ESP reboots, over and over, as long as there is no tunnel. With `0s` the heater or cooler control simply keeps running.

`update_interval: 2s` is needed with DDNS providers whose address has a short time to live (TTL). With a TTL of 10 seconds the address has otherwise always expired by the next attempt 10 seconds later. The tunnel then never comes up, the log shows `Waiting for endpoint IP address to be available` endlessly. The setting does no harm with a long TTL either.

## Step 3: Flash and check

Flash the ESP via USB or via OTA on the same network. After start-up the log should show:

```
[D][sntp]: Synchronized time: …
[I][wireguard]: Connection started
[I][wireguard]: Remote peer is online (latest handshake …)
```

This can take about a minute, because the time has to be there first.

The `sntp` line and the waiting messages from the troubleshooting guide only appear in the log with `logger: level: DEBUG`. The heater examples are set up like that. The cooler examples only log `INFO` and not to serial at all (`baud_rate: 0`). To check, set `level: DEBUG` and `baud_rate: 115200` there.

Once everything works, `logs: wireguard: INFO` under `logger:` hides the status line that otherwise comes every two seconds. Remove the line again for troubleshooting, otherwise most messages from the [troubleshooting guide](TROUBLESHOOTING.en.md#6-remote-access-via-vpn) are missing.

## Step 4: Add it in Home Assistant

Home Assistant finds devices on its own network automatically (mDNS). That does not work through the tunnel, so you add the ESP by hand once.

API, new device: Settings → Devices & services → Add integration → ESPHome. Enter the tunnel IP as host (`192.168.178.201` in the example), port 6053, then the API key from the YAML.

API, device already added: On the device's ESPHome entry, use the "Reconfigure" menu and change the host to the tunnel IP. The entities are kept.

MQTT: Enter the broker's IP in the home network, for example the one of Home Assistant. In the examples it goes into `secrets.yaml` as `mqtt_broker`. Home Assistant creates the entities itself through MQTT discovery. The `netmask` has to be right for this.

## Good to know

The heater or cooler control does not depend on the tunnel. If it drops, the ESP keeps regulating, Home Assistant just cannot see it in the meantime.

If the connection drops, for example with the forced reconnect at home or a Wi-Fi change in the vehicle, the ESP sets up the tunnel again within about four minutes and looks up the DDNS name again. It does not need a reboot for that.

If the vehicle is at home and the ESP is on the home Wi-Fi, that is not tested. Home Assistant then only reaches the ESP over the API if the tunnel also comes up from inside the home network via the DDNS name. Whether that works depends on the router. Also, the ESP is then on the home network itself, so the requirement "Different networks" is not met. With the Fritzbox, Wi-Fi and tunnel IP are even on the same network.

OTA updates through the tunnel are not tested. If in doubt, flash on the same network or via USB.

Error messages and their causes are in the [troubleshooting guide](TROUBLESHOOTING.en.md#6-remote-access-via-vpn).

## Trademark notice

"WireGuard" and the "WireGuard" logo are registered trademarks of Jason A. Donenfeld.

This project is not affiliated with, endorsed by or supported by the WireGuard project. The name is used here only for the ESPHome component `wireguard` and the type of VPN server. More about WireGuard: [wireguard.com](https://www.wireguard.com/)
