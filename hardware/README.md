# Hardware-Aufbau: Truma LIN-Bus Adapter

🇩🇪 Deutsch | [🇬🇧 English](README.en.md)

Dieses Dokument beschreibt den Aufbau des Hardware-Adapters, der einen ESP32-S3
über den LIN-Bus mit einer Truma Combi-Heizung verbindet und die Steuerung via
Home Assistant im Wohnmobil ermöglicht.

---

## Benötigte Teile

| Nr. | Komponente | Modell / Hinweis |
|---|---|---|
| 1 | Mikrocontroller | z. B. Waveshare ESP32-S3-DEV-KIT-N8R8 |
| 2 | LIN-Transceiver | z. B. TJA1020-Modul (FST T151) oder WomoLIN Board v2 |
| 3 | Spannungswandler | z. B. DC/DC-Konverter 12V → 5V, mind. 500 mA |
| 4 | Anschlusskabel | RJ12-Stecker 6-polig (Truma-Port) |
| 5 | Kabel | Litze ≥ 0,5 mm², verschiedene Farben empfohlen |
| 6 | Sicherung | 1A Flachsicherung inkl. Halter |

---

## Sicherheitshinweise

> ⚠️ **Plus (+) und Minus (−) niemals vertauschen** — das beschädigt ESP32 und
> LIN-Transceiver sofort und dauerhaft.

> ⚠️ **Der LIN-Transceiver benötigt 12V direkt vom Bordnetz** — nicht vom 5V-Ausgang
> des DC/DC-Konverters.

> ✅ **Erst alle Verbindungen herstellen, dann Strom einschalten.**

> ✅ **1A-Sicherung** in der 12V Plus-Leitung empfohlen, möglichst nahe an der Batterie.

---

## Verdrahtungsplan

<img src="../img/Wiring.webp" width="700" alt="Montage- &amp; Verdrahtungsplan">

---

## Schritt-für-Schritt

### Schritt 1 — 12V Bordnetz → DC/DC-Konverter

Der Konverter wandelt die 12V Bordspannung auf die 5V um, die der ESP32-S3 benötigt.

| Kabel | Von | Zu |
|---|---|---|
| Rot | 12V Bordnetz (+) | DC/DC Eingang (+) |
| Schwarz | 12V Bordnetz (−) | DC/DC Eingang (−) |

> Sicherung in die rote Plus-Leitung einschleifen.

---

### Schritt 2 — DC/DC-Konverter → ESP32-S3

| Kabel | Von | Zu |
|---|---|---|
| Rot | DC/DC Ausgang (+) | ESP32-S3 **5V-Pin** |
| Schwarz | DC/DC Ausgang (−) | ESP32-S3 **GND-Pin** |

> Den **5V-Pin** verwenden — nicht den 3,3V-Pin!

---

### Schritt 3 — ESP32-S3 → LIN-Transceiver

| Kabel | ESP32-S3 | LIN-Transceiver |
|---|---|---|
| Blau | GPIO18 | TX |
| Grün | GPIO8 | RX |
| Schwarz | GND | GND |

> TX und RX aus Sicht des ESP32: **TX = senden**, **RX = empfangen**.
> Beim klassischen ESP32 nutzen die Beispiele GPIO17 (TX) und GPIO16 (RX).

> ⚠️ **Beschriftung prüfen:** Manche als T151 verkaufte Module beschriften TX und RX aus Sicht des
> Transceivers. Dort ist die Klemme „TX“ der Ausgang des Moduls und gehört an den RX-Pin des ESP, die
> Klemme „RX“ an den TX-Pin. Findet die CP Plus die iNet-Box beim Anlernen nicht, TX und RX tauschen:
> entweder die beiden Kabel umstecken oder in der YAML `tx_pin` und `rx_pin` tauschen.
>
> Vor dem Anschließen des ESP lässt sich das auch messen: 12V an das Modul legen, die Spannung an TX und
> RX gegen GND messen und LIN kurz gegen GND ziehen. Die Klemme, deren Spannung dabei auf 0V fällt, ist
> der Ausgang des Transceivers und kommt an den RX-Pin des ESP. Zeigt keine der beiden Klemmen eine
> Spannung, hat das Modul keinen eigenen Pull-up am Ausgang und die Messung hilft nicht weiter.

> ⚠️ **Pegel am Ausgang:** Liegen dort 5V an, braucht der RX-Pin des ESP einen Spannungsteiler,
> der ESP32 verträgt nur 3,3V.

---

### Schritt 4 — LIN-Transceiver → RJ12 (Truma-Port)

<img src="../img/PIN.webp" width="300" alt="RJ12 Pin-Belegung">

| Kabel | Von | Zu |
|---|---|---|
| Orange | TJA1020 LIN | RJ12 **Pin 3** |
| Blau | TJA1020 GND | RJ12 **Pin 5** |

---

### Schritt 5 — 12V Bordnetz → LIN-Transceiver (zuletzt!)

| Kabel | Von | Zu |
|---|---|---|
| Rot | 12V Bordnetz (+) | TJA1020 **12V-Eingang** |

> Zweite **1A-Sicherung** in die rote Plus-Leitung zum TJA1020 einschleifen.

> Die genaue Bezeichnung des 12V-Anschlusses variiert je nach Boardtyp
> (FST T151, WomoLIN Board v2 o. ä.) — bitte Datenblatt des jeweiligen Moduls beachten.

---

## Alle Verbindungen im Überblick

| # | Von | Zu | Spannung |
|---|---|---|---|
| 1 | 12V Bordnetz (+) | DC/DC Eingang (+) | 12V |
| 2 | 12V Bordnetz (−) | DC/DC Eingang (−) | GND |
| 3 | DC/DC Ausgang (+) | ESP32-S3 5V-Pin | 5V |
| 4 | DC/DC Ausgang (−) | ESP32-S3 GND-Pin | GND |
| 5 | ESP32-S3 GPIO18 | TJA1020 TX | 3,3V |
| 6 | TJA1020 RX | ESP32-S3 GPIO8 | 3,3V |
| 7 | ESP32-S3 GND | TJA1020 GND | GND |
| 8 | 12V Bordnetz (+) | TJA1020 12V-Eingang | 12V |
| 9 | TJA1020 LIN | RJ12 Pin 3 | LIN-Signal |
| 10 | TJA1020 GND | RJ12 Pin 5 | GND |

---

## Vor dem ersten Einschalten

- [ ] Plus und Minus überall korrekt gepolt?
- [ ] Kein Kabel eingeklemmt oder beschädigt?
- [ ] RJ12-Stecker fest eingesteckt?
- [ ] Sicherung eingesetzt?

---

## Fehlersuche

| Problem | Mögliche Ursache | Lösung |
|---|---|---|
| ESP32 erscheint nicht im WLAN | Falsche WLAN-Daten in der Firmware | Firmware mit korrekten Zugangsdaten neu flashen |
| Kein LIN-Signal | 12V fehlt am LIN-Transceiver | Verbindung #8 und Sicherung prüfen |
| CP Plus findet die iNet-Box nicht, keine LIN-Frames im Log | TX und RX vertauscht (Modul aus Sicht des Transceivers beschriftet) | TX und RX tauschen, siehe Schritt 3 |
| ESP32 startet nicht | Keine 5V-Versorgung | Ausgangsspannung des DC/DC-Konverters messen |
| Truma reagiert nicht | RJ12 Pin-Belegung falsch | Pin 3 (LIN) und Pin 5 (GND) am RJ12-Stecker prüfen |

---

## ESPHome-Konfiguration

Die passenden Beispiel-YAMLs sind im Repository verfügbar:
**[github.com/havanti/esphome-truma](https://github.com/havanti/esphome-truma)**

Für den ESP32-S3 die passende Variante wählen:

| Heizungstyp | Beispieldatei |
|---|---|
| Truma Combi 4/6 kW Gas | [`ESP32-S3_truma_4-6_Gas_example.yaml`](../ESP32-S3_truma_4-6_Gas_example.yaml) |
| Truma Combi 6 kW Diesel (6DE) | [`ESP32-S3_truma_6DE_Diesel_example.yaml`](../ESP32-S3_truma_6DE_Diesel_example.yaml) |

Beide gibt es auch als MQTT-Variante (`…_MQTT_example.yaml`), siehe [Home Assistant API oder MQTT](../README.md#home-assistant-api-oder-mqtt--anbindung-wählen).

**Onboard-LED (Waveshare ESP32-S3):** Der Waveshare ESP32-S3-DEV-KIT-N8R8 besitzt eine WS2812-RGB-LED auf GPIO38. Die Beispiel-YAMLs nutzen diese als Statusanzeige — wenn Verkabelung und Konfiguration korrekt sind, blinkt die LED **grün** (CP Plus verbunden) bzw. **blau** (LIN-Daten werden gesendet).

**Mindestversion:** ESPHome 2026.12.2

**CP Plus vs. iNet Box:** Die Beispiel-YAMLs verwenden `lin_checksum: VERSION_2` (für CP Plus).
Mit `VERSION_1` kommt keine Verbindung zustande, siehe [TROUBLESHOOTING.md](../TROUBLESHOOTING.md).
