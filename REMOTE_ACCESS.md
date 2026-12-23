# Fernzugriff per VPN

🇩🇪 Deutsch | [🇬🇧 English](REMOTE_ACCESS.en.md)

Mit dieser Anleitung erreicht Home Assistant zu Hause den ESP im Wohnmobil, egal wo das Fahrzeug gerade steht. Der ESP baut dafür selbst einen VPN-Tunnel zum Router zu Hause auf. Das erledigt der ESPHome-Baustein `wireguard`. Am Code von `truma_inetbox` ändert sich nichts, alles steht in der YAML.

## Brauche ich das?

Der Tunnel lohnt sich nur, wenn das Gegenstück des ESP zu Hause steht: Home Assistant (bei der API) oder der MQTT-Broker (bei MQTT). Der ESP im Fahrzeug hängt dann über den mobilen Router (LTE) im Internet und kommt ohne Tunnel nicht ins Heimnetz.

Nicht nötig ist er in diesen Fällen:

- Home Assistant oder der Broker laufen im Fahrzeug. ESP und Gegenstück sind dann im selben Netz.
- Der Broker steht im Internet, zum Beispiel bei einem MQTT-Anbieter oder auf einem gemieteten Server. Der ESP verbindet sich dann direkt dorthin.
- Der Router im Fahrzeug verbindet sein Netz selbst mit zu Hause, zum Beispiel mit einem eigenen VPN-Tunnel oder über Tailscale (oder den selbst betriebenen Headscale) mit freigegebenem Subnetz (Subnet-Router). Dann erreicht Home Assistant alle Geräte dahinter, ohne dass am ESP etwas zu tun ist. Home Assistant braucht dafür selbst Zugang zu diesem Netz, bei Tailscale zum Beispiel über das Add-on.

## Voraussetzungen

| Was | Warum |
|---|---|
| VPN-Server (WireGuard) zu Hause | Viele Router bringen das mit, die Fritzbox zum Beispiel ab FRITZ!OS 7.50. |
| Öffentliche IPv4-Adresse zu Hause | Der ESP muss den Router von außen erreichen. Mit DS-Lite (von außen nur über IPv6 erreichbar) klappt das in der Regel nicht, denn der Baustein kann nur IPv4. Ob du DS-Lite hast, steht in der Übersicht deines Routers oder im Vertrag. |
| DDNS-Name | Die Adresse zu Hause ändert sich, zum Beispiel bei der täglichen Zwangstrennung. Ein DDNS-Name (MyFRITZ!, ipv64, DuckDNS …) zeigt immer auf die aktuelle Adresse. |
| Verschiedene Netze zu Hause und im Fahrzeug | Nutzen beide Router dasselbe Netz, zum Beispiel beide `192.168.1.x`, findet der ESP das Heimnetz nicht. Dann einen der beiden Router auf ein anderes Netz umstellen. |
| ESPHome 2026.12.2 oder neuer | wie bei den Beispielen |

## Schritt 1: Zugang am Router anlegen

Lege am Router einen neuen VPN-Zugang für ein einzelnes Gerät an. Wie das geht, steht in der Anleitung deines Routers. Am Ende bietet der Router eine Konfigurationsdatei an, meist mit der Endung `.conf`. Speichere sie, sie sieht ungefähr so aus:

```ini
[Interface]
PrivateKey = <geheimer Schlüssel des ESP>
Address = 192.168.178.201/24
DNS = 192.168.178.1

[Peer]
PublicKey = <öffentlicher Schlüssel des Routers>
PresharedKey = <geheimer Zusatzschlüssel>
AllowedIPs = 192.168.178.0/24
Endpoint = meinname.example.net:51820
PersistentKeepalive = 25
```

Die Datei enthält geheime Schlüssel. Gib sie nicht weiter und lade sie nirgends hoch.

Manche Server erzeugen keine Datei, sondern wollen den öffentlichen Schlüssel des Geräts haben. Dann erzeugst du ein Schlüsselpaar, zum Beispiel mit `wg genkey | tee privat.key | wg pubkey`. Der öffentliche Schlüssel kommt in den Server, der private in die `secrets.yaml`.

## Schritt 2: Werte in die YAML übertragen

Die Schlüssel kommen in die `secrets.yaml`:

```yaml
wg_private_key: "…"        # [Interface] PrivateKey
wg_peer_public_key: "…"    # [Peer] PublicKey
wg_preshared_key: "…"      # [Peer] PresharedKey, nur falls vorhanden
```

So gehören die Zeilen der `.conf` zu den Einträgen in der YAML:

| Zeile in der `.conf` | Eintrag in der YAML | Hinweis |
|---|---|---|
| `[Interface] PrivateKey` | `private_key` | über `secrets.yaml` |
| `[Interface] Address` | `address` und `netmask` | in `address` nur die IPv4 ohne `/24`, eine IPv6 weglassen, zur `netmask` siehe unten |
| `[Interface] DNS` | entfällt | wird nicht gebraucht |
| `[Interface] MTU` | entfällt | nicht einstellbar, fest 1420 |
| `[Peer] PublicKey` | `peer_public_key` | über `secrets.yaml` |
| `[Peer] PresharedKey` | `peer_preshared_key` | Zeile löschen, wenn es keinen gibt |
| `[Peer] AllowedIPs` | `peer_allowed_ips` | nur das Heimnetz, `0.0.0.0/0` und IPv6-Einträge wie `::/0` weglassen |
| `[Peer] Endpoint` | `peer_endpoint` und `peer_port` | Name vor dem Doppelpunkt, Zahl dahinter |
| `[Peer] PersistentKeepalive` | `peer_persistent_keepalive` | `25s` |

Diesen Block ans Ende der YAML setzen und die Beispielwerte durch deine ersetzen:

```yaml
wireguard:
  time_id: sntp_time
  address: 192.168.178.201                      # [Interface] Address, ohne /24
  netmask: 255.255.255.0                        # siehe „Die richtige netmask“
  private_key: !secret wg_private_key
  peer_endpoint: meinname.example.net           # [Peer] Endpoint, Teil vor dem ":"
  peer_port: 51820                              # [Peer] Endpoint, Zahl nach dem ":"
  peer_public_key: !secret wg_peer_public_key
  peer_preshared_key: !secret wg_preshared_key  # Zeile löschen, falls nicht vorhanden
  peer_allowed_ips:
    - 192.168.178.0/24                          # Heimnetz, nicht 0.0.0.0/0
  peer_persistent_keepalive: 25s                # hält den Tunnel im Mobilfunk offen
  reboot_timeout: 0s                            # die Steuerung läuft auch ohne Tunnel weiter
  update_interval: 2s                           # nötig bei DDNS mit kurzer TTL
```

Je nach Beispiel bekommen die Abschnitte `time:` und `api:` noch einen Eintrag. Lege vorhandene Abschnitte nicht ein zweites Mal an, ESPHome meldet sonst einen Fehler.

Unter `time:` kommt eine zweite Uhrzeit-Quelle dazu. Der Tunnel braucht die Uhrzeit, bevor er steht, die Zeit von Home Assistant käme aber erst durch den Tunnel. Die MQTT-Beispiele der Heizung haben `sntp_time` schon, dort entfällt dieser Schritt. Die Kühlbox-Beispiele haben gar keinen Abschnitt `time:`, dort legst du ihn mit dem `sntp`-Eintrag neu an.

```yaml
time:
  - platform: homeassistant      # steht schon da
    id: homeassistant_time
    # …
  - platform: sntp               # neu
    id: sntp_time
    timezone: Europe/Berlin
```

Unter `api:` muss `reboot_timeout: 0s` stehen, das gilt nur für die API-Beispiele. Seit 1.1.4 ist die Zeile dort schon enthalten. Ohne sie startet der ESP neu, wenn sich 15 Minuten lang kein Home Assistant verbunden hat. Mit Home Assistant zu Hause passiert das bei jedem längeren Funkloch. Die MQTT-Beispiele haben unter `mqtt:` schon `reboot_timeout: 0s`.

```yaml
api:
  encryption:                    # steht schon da
    key: !secret api_encryption_key
  reboot_timeout: 0s             # in älteren Beispielen ergänzen
```

### Die richtige netmask

Der ESP schickt nur die Verbindungen durch den Tunnel, deren Ziel im Netz aus `address` und `netmask` liegt. `peer_allowed_ips` regelt das nicht, es filtert nur. Mit dem Standardwert `255.255.255.255` kommt Home Assistant über die API zwar zum ESP durch. MQTT läuft dann aber am Tunnel vorbei, weil der ESP selbst den Broker anruft.

Liegt die Tunnel-IP im Heimnetz, wie bei der Fritzbox (zum Beispiel `192.168.178.201` bei Heimnetz `192.168.178.x`), gilt `netmask: 255.255.255.0`.

Liegt die Tunnel-IP in einem eigenen Netz, muss die Maske beide Netze abdecken. Bei `192.168.179.2` und Heimnetz `192.168.178.x` passt zum Beispiel `255.255.254.0`. Die Maske darf aber nicht das Netz im Fahrzeug einschließen. Bei ganz verschiedenen Netzen wie `10.6.0.x` und `192.168.178.x` gibt es keine passende Maske. Dann funktioniert nur die API über den Tunnel, MQTT nicht. Am einfachsten ist es, wenn der Router die Tunnel-IP aus dem Heimnetz vergibt. Manche Router brauchen dafür zusätzlich Proxy-ARP am Heimnetz, sonst findet Home Assistant den ESP nicht.

### Was die Einstellungen bewirken

`peer_persistent_keepalive: 25s` schickt alle 25 Sekunden ein kleines Paket. Ohne das schließt der Mobilfunk-Router die Verbindung nach kurzer Zeit. Home Assistant kommt dann nicht mehr zum ESP durch. Zusammen mit dem Schlüsselwechsel alle zwei Minuten braucht der Tunnel ohne Nutzdaten geschätzt 10 bis 15 MB im Monat, dazu kommen die Werte selbst.

`reboot_timeout: 0s` ist wichtig, bei `wireguard:` und bei `api:`. Der Standardwert sind jeweils 15 Minuten, danach startet der ESP neu, ständig, solange kein Tunnel da ist. Mit `0s` läuft die Steuerung von Heizung oder Kühlbox einfach weiter.

`update_interval: 2s` braucht man bei DDNS-Anbietern mit kurzer Gültigkeitsdauer (TTL) der Adresse. Bei einer TTL von 10 Sekunden ist die Adresse sonst beim nächsten Versuch nach 10 Sekunden jedes Mal schon wieder abgelaufen. Der Tunnel kommt dann nie zustande, im Log steht endlos `Waiting for endpoint IP address to be available`. Die Einstellung schadet auch bei langer TTL nicht.

## Schritt 3: Flashen und prüfen

Flashe den ESP per USB oder per OTA im selben Netz. Nach dem Start sollte im Log stehen:

```
[D][sntp]: Synchronized time: …
[I][wireguard]: Connection started
[I][wireguard]: Remote peer is online (latest handshake …)
```

Bis dahin kann etwa eine Minute vergehen, denn zuerst muss die Uhrzeit da sein.

Die `sntp`-Zeile und die Wartemeldungen aus der Fehlersuche stehen nur mit `logger: level: DEBUG` im Log. Die Heizungs-Beispiele sind so eingestellt. Die Kühlbox-Beispiele loggen nur `INFO` und gar nicht seriell (`baud_rate: 0`). Zum Prüfen dort `level: DEBUG` und `baud_rate: 115200` setzen.

Läuft alles, blendet `logs: wireguard: INFO` unter `logger:` die Statuszeile aus, die sonst alle zwei Sekunden kommt. Zur Fehlersuche die Zeile wieder entfernen, sonst fehlen die meisten Meldungen aus der [Fehlersuche](TROUBLESHOOTING.md#6-fernzugriff-per-vpn).

## Schritt 4: In Home Assistant eintragen

Home Assistant findet Geräte im eigenen Netz automatisch (mDNS). Durch den Tunnel geht das nicht, deshalb trägst du den ESP einmal von Hand ein.

API, Gerät neu: Einstellungen → Geräte & Dienste → Integration hinzufügen → ESPHome. Als Host die Tunnel-IP eingeben (im Beispiel `192.168.178.201`), Port 6053, dann den API-Schlüssel aus der YAML.

API, Gerät schon eingebunden: Beim ESPHome-Eintrag des Geräts über das Menü „Neu konfigurieren“ den Host auf die Tunnel-IP ändern. Die Entitäten bleiben dabei erhalten.

MQTT: Als Broker die IP im Heimnetz eintragen, zum Beispiel die von Home Assistant. In den Beispielen steht sie in der `secrets.yaml` bei `mqtt_broker`. Home Assistant legt die Entitäten über MQTT-Discovery selbst an. Dafür muss die `netmask` stimmen.

## Gut zu wissen

Die Steuerung von Heizung oder Kühlbox hängt nicht am Tunnel. Fällt er aus, regelt der ESP weiter, nur Home Assistant sieht ihn so lange nicht.

Fällt die Verbindung weg, etwa bei der Zwangstrennung zu Hause oder einem WLAN-Wechsel im Fahrzeug, baut der ESP den Tunnel spätestens nach etwa vier Minuten neu auf und fragt dabei den DDNS-Namen neu ab. Einen Neustart braucht er dafür nicht.

Steht das Fahrzeug zu Hause und der ESP ist im Heim-WLAN, ist das nicht getestet. Home Assistant erreicht den ESP über die API dann nur, wenn der Tunnel auch aus dem Heimnetz über den DDNS-Namen zustande kommt. Ob das klappt, hängt vom Router ab. Außerdem ist der ESP dann selbst im Heimnetz, die Voraussetzung „Verschiedene Netze“ ist also nicht erfüllt. Bei der Fritzbox liegen WLAN und Tunnel-IP sogar im selben Netz.

Updates per OTA durch den Tunnel sind nicht getestet. Im Zweifel im selben Netz oder per USB flashen.

Fehlermeldungen und ihre Ursachen stehen in der [Fehlersuche](TROUBLESHOOTING.md#6-fernzugriff-per-vpn).

## Markenhinweis

„WireGuard“ und das „WireGuard“-Logo sind eingetragene Marken von Jason A. Donenfeld.

Dieses Projekt steht in keiner Verbindung zum WireGuard-Projekt und wird von ihm weder empfohlen noch unterstützt. Der Name bezeichnet hier nur den ESPHome-Baustein `wireguard` und die Art des VPN-Servers. Mehr zu WireGuard: [wireguard.com](https://www.wireguard.com/)
