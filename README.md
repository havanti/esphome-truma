# <img src="img/logo.svg" width="48" align="top" alt=""> esphome-truma

<p>
  <a href="https://github.com/havanti/esphome-truma/releases"><img src="https://img.shields.io/github/v/release/havanti/esphome-truma?style=for-the-badge&color=blue" height="36" alt="Release"></a>
  <a href="https://github.com/havanti/esphome-truma"><img src="https://img.shields.io/github/stars/havanti/esphome-truma?style=for-the-badge&color=yellow" height="36" alt="Stars"></a>
  <a href="https://esphome.io"><img src="https://img.shields.io/badge/ESPHome-%E2%89%A52026.12.3-blue?style=for-the-badge" height="36" alt="ESPHome ≥ 2026.12.3"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg?style=for-the-badge" height="36" alt="License: GPL v3"></a>
</p>

**Truma-Heizung, Aventa, Kühlbox und mehr vom Handy aus steuern**<br>
mit einem ESP32 im Wohnmobil, über Home Assistant oder MQTT.

> [!TIP]
> ### ☕ Unterstützung
> Wem die Weiterpflege dieses Forks hilft (neue Funktionen, Fehlerbehebungen, Doku und Support laufen in meiner Freizeit), der darf mir gern einen Kaffee ausgeben: **[paypal.me/rzaenger](https://paypal.me/rzaenger)**. Kein Muss, ein Stern ⭐ erfreut mich genauso.

🇩🇪 Deutsch | [🇬🇧 English](README.en.md)

> 🔴 **Hinweis**
>
> **Neu in 1.1.7:** Die Uhrzeit wird jetzt auch an einer CP Plus C3 gesetzt. Eine CP Plus 3.00.01, die als nicht „iNet ready“ galt, wurde am Prüfaufbau vollständig getestet. Sie steuert die Heizung wie die 4.04.01.
>
> **Neu in 1.1.6:** Lehnt die CP Plus einen Befehl ab, geht der nächste Befehl nicht mehr verloren.

<p align="center">
  <img src="img/havanti.webp" width="1000" alt="Home Assistant über die native API oder ein MQTT-Broker (Node-RED, ioBroker, openHAB) am ESP32 bzw. ESP32-S3, der per LIN mit der CP Plus (Combi, Aventa) und per Bluetooth LE mit Kühlbox (C44, C69 DZ, C96 DZ) und Reifendrucksensoren spricht">
</p>

## Konfiguration zusammenklicken

Geräte und Funktionen auswählen, fertige YAML und passende leere `secrets.yaml` herunterladen. Ohne YAML-Kenntnisse
und ohne Anmeldung. MAC-Adressen, IP-Adressen und Passwörter fragt die Seite nicht ab.

<p align="center">
  <a href="https://havanti.github.io/esphome-truma/?lang=de"><img src="https://img.shields.io/badge/Konfigurator_%C3%B6ffnen-0b5cad?style=for-the-badge" height="44" alt="Konfigurator öffnen"></a>
</p>

## Unterstützte Geräte

| Gerät | Weg | Was geht | Beispiel<br>ESP32 | Beispiel<br>ESP32-S3 |
|:---|:---:|:---|:---:|:---:|
| **Combi 4/6 Gas** | LIN | Raum, Boiler, Energiemix, Timer, Uhr | [API](ESP32_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_4-6_Gas_MQTT_example.yaml) | [API](ESP32-S3_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_4-6_Gas_MQTT_example.yaml) |
| **Combi 6 DE Diesel** | LIN | wie Gas, dazu Landstrom (Entkokung nur S3) | [API](ESP32_truma_6DE_Diesel_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_6DE_Diesel_MQTT_example.yaml) | [API](ESP32-S3_truma_6DE_Diesel_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_6DE_Diesel_MQTT_example.yaml) |
| **Aventa Gen 2** | LIN | alle Modi, Lüfter, Licht, AUTO der CP Plus | – | [API](ESP32-S3_truma_Aventa_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_Aventa_MQTT_example.yaml) |
| **Kühlbox C44** | BLE | Ein/Aus, Sollwert, Turbo, Kompressor | [API](ESP32_truma_cooler_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_cooler_MQTT_example.yaml) | – |
| **Kühlbox C69&nbsp;/&nbsp;C96&nbsp;DZ** | BLE | zwei Zonen, je Soll- und Ist-Temperatur | [API](ESP32_truma_cooler_C69_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_cooler_C69_MQTT_example.yaml) | – |
| **Reifendrucksensoren** | BLE | vier Reifen: Druck, Temperatur, Batterie | – | [Gas](ESP32-S3_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[Diesel](ESP32-S3_truma_6DE_Diesel_example.yaml) |

> **Für Heizung und Klima wird ein ESP32-S3 mit Octal-PSRAM (N8R8 oder N16R8) dringend empfohlen.** Darauf wird
> entwickelt und getestet. Ohne Octal-PSRAM starten die S3-Beispiele nicht. Aventa, Entkokung und Reifendruck gibt es nur als S3-Beispiel. [Vergleich](CONFIGURATION.md#hardware-variante-wählen)

Die Kühlbox-Beispiele sind für einen eigenen ESP32 wie den M5Stack Atom Lite gedacht.

API für Home Assistant, MQTT für Node-RED, ioBroker, openHAB oder einen vorhandenen Broker.

## Schnellstart

Der [Konfigurator](https://havanti.github.io/esphome-truma/?lang=de) ersetzt Schritt 2 und erstellt die Dateien
für 3 und 4. Schlüssel, Zugangsdaten und MAC-Adressen selbst in die `secrets.yaml` eintragen, dann weiter mit Schritt 5.
Ohne Konfigurator:

1. **Hardware aufbauen** → [Verdrahtung & Teileliste](hardware/README.md)
2. **Beispiel wählen** → passende YAML aus der Tabelle oben, für Heizung und Klima am besten die für den ESP32-S3:
   [Unterschiede und Pins](CONFIGURATION.md#hardware-variante-wählen)
3. **`secrets.yaml` anlegen**, im selben Ordner wie die YAML:

   ```yaml
   wifi_Mobile_ssid: "MobileSSID"
   wifi_Mobile_password: "MobilePasswort"
   wifi_Home_ssid: "HeimSSID"
   wifi_Home_password: "HeimPasswort"
   api_encryption_key: "32-Byte-Base64-Schlüssel"
   ```

   Den `api`-Schlüssel erzeugt zum Beispiel `openssl rand -base64 32`. Ein leerer Schlüssel wird seit ESPHome 2026.9.0
   abgelehnt. Die MQTT-Varianten brauchen statt `api_encryption_key` die Einträge `mqtt_broker`, `mqtt_username`,
   `mqtt_password` und `ota_encryption_key`, siehe [Umstellen auf MQTT](CONFIGURATION.md#umstellen-auf-mqtt).
4. **MAC-Adressen eintragen**, sonst bricht ESPHome beim Platzhalter `XX:XX:XX:XX:XX:XX` ab:
   - ESP32-S3 Gas und Diesel: die vier Reifendrucksensoren. Ohne Sensoren den ganzen Block `on_ble_advertise:` löschen.
   - Kühlbox: die MAC-Adresse der Kühlbox
5. **Flashen** → `esphome run <config>.yaml`, beim ersten Mal per USB, danach über WLAN
6. **Verbinden** → Bei Heizung und Klima die CP Plus
   [neu anlernen](TROUBLESHOOTING.md#1b-cp-plus-braucht-einen-freien-slave-slot-neu-anlernen). Home Assistant findet das
   Gerät und fragt nach dem `api`-Schlüssel. Über MQTT legt die Discovery die Entitäten an.

Probleme bei der Inbetriebnahme? → [Fehlersuche (TROUBLESHOOTING.md)](TROUBLESHOOTING.md)

## Kompatibilität

Erfordert ESPHome >= 2026.12.3. Alle Combi-Modelle mit Leistung und Brennstoff stehen in der
[Modellübersicht](CONFIGURATION.md#unterstützte-modelle).

> **Hinweis zur Kompatibilität:** Entwickelt und getestet mit einer Truma Combi 6DE (Baujahr 2018, Eberspächer-Brenner). Ob andere Modelle und insbesondere neuere Diesel-Generationen mit einem von Truma selbst entwickelten Brenner (ohne Eberspächer) ebenfalls kompatibel sind, ist nicht sichergestellt. Rückmeldungen dazu sind sehr willkommen — bitte ein [Issue](https://github.com/havanti/esphome-truma/issues) öffnen.

> **CP Plus:** Am Prüfaufbau getestet mit einer CP Plus 4.04.01 und einer CP Plus 3.00.01. Die 3.00.01 galt als nicht „iNet ready“. Mit ihr liefen am Prüfaufbau alle Heizungsfunktionen, geprüft über die API und in einer Auswahl über MQTT: Raumtemperatur, Warmwasser, Energieart, Lüfterstufe, Timer und Uhrzeit. Im direkten Vergleich nahm sie dieselben Befehle an wie die 4.04.01 und gab dieselben Werte an die Heizung weiter. Sie meldet weniger zurück: Der Zustand des Timers und die Uhrzeit kommen nicht in Home Assistant an, der Schalter für den Timer bleibt deshalb auf „aus“. Eine bei ausgeschalteter Heizung geänderte Energieart erscheint erst, wenn Heizung oder Warmwasser wieder laufen. Seit 1.0.42 läuft auch die ältere CP Plus C3, getestet von Marco an einer C3.00.00 mit Combi 6 Gas (Issue #29), dort auch die Lüfterauswahl Eco/High. Seit 1.1.7 setzt die Komponente auch an einer C3 die Uhrzeit, am Prüfaufbau mit der 3.00.01 bestätigt, an der C3.00.00 noch nicht.

## Home Assistant API oder MQTT — Anbindung wählen

Wer nur Home Assistant nutzt, bleibt bei der API. MQTT lohnt sich, wenn Node-RED, ioBroker oder openHAB mitlesen oder
schalten sollen oder ohnehin ein Broker läuft. Zu jedem Beispiel gibt es eine MQTT-Variante mit `_MQTT_` im Dateinamen.
MQTT ist am Prüfaufbau mit CP Plus getestet, im Fahrzeug noch nicht bestätigt.

- [Vergleich, Umstellen und Topics](CONFIGURATION.md#home-assistant-api-oder-mqtt)
- [Ohne Home Assistant im Fahrzeug](CONFIGURATION.md#ohne-home-assistant-im-fahrzeug), Broker im Fahrzeug, zu Hause oder im
  Internet
- [Fernzugriff per VPN](REMOTE_ACCESS.md), wenn Home Assistant oder der Broker zu Hause steht

## Funktionen

| Funktion | Inhalt |
|:---|:---|
| [Aventa Gen 2](FEATURES.md#aventa-gen-2) | Modi, Lüfter, AUTO der CP Plus, Licht |
| [Diesel-Entkokung](FEATURES.md#diesel-entkokung) | 45-Minuten-Zyklus, Knöpfe in Home Assistant, Restzeit (nur ESP32-S3) |
| [Feinabstimmung, Überwachung, Stabilität](FEATURES.md#feinabstimmung-überwachung-stabilität) | WLAN, Diagnose-Sensoren, Busverkehr mitschneiden |
| [Kühlbox C-Serie](FEATURES.md#kühlbox-c-serie) | Modelle, Einrichtung, Funktionen |
| [Reifendruck (TPMS)](FEATURES.md#reifendruck-tpms) | vier Sensoren über BLE |
| [Status-LED (ESP32-S3)](FEATURES.md#status-led-esp32-s3) | CP-Plus-Verbindung und gesendete Befehle auf der Onboard-LED |

## Eigene Konfiguration

- [Minimalbeispiel](CONFIGURATION.md#minimalbeispiel)
- [ESPHome-Komponenten](CONFIGURATION.md#esphome-komponenten), alle Entitäten und Aktionen
- [`uart` von ESPHome](CONFIGURATION.md#uart-von-esphome-optional-ab-1056) oder die eigene
- [OTA](CONFIGURATION.md#ota-over-the-air-update), Updates über WLAN
- [Webserver](CONFIGURATION.md#webserver-optional), in den Beispielen ausgeschaltet. Ohne Passwort kann jeder im selben
  WLAN die Geräte schalten.

## Feste Version verwenden

Die Beispiele laden bei jedem Kompilieren den neuesten Stand aus `main`. Wer lieber bei einer bestimmten Version bleibt,
trägt sie unter `source` als `ref` ein:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
      ref: v1.1.2
    components: [truma_inetbox]   # wie im eigenen Beispiel lassen
```

Alle Versionen stehen unter [Releases](https://github.com/havanti/esphome-truma/releases). Fehlerbehebungen kommen dann
erst an, wenn die Version in der YAML geändert wird. Nach einem ESPHome-Update kann eine neuere Version nötig sein.
Vor 1.0.56 brauchen Heizung und Klima `components: [truma_inetbox, uart]`.

## Danksagungen

Ein herzliches Dankeschön gilt **[Fabian Schmidt](https://github.com/Fabian-Schmidt)**, dessen herausragende Arbeit am originalen [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox)-Repository überhaupt erst alles möglich gemacht hat. Dieses Projekt ist ein Fork seiner Arbeit. Ohne sein Engagement und seine Fachkenntnis wäre nichts davon entstanden. Danke, Fabian!

Dieses Projekt baut außerdem auf der Vorarbeit des [WomoLIN-Projekts](https://github.com/muccc/WomoLIN) und [Daniel Fetts inetbox.py](https://github.com/danielfett/inetbox.py) sowie [mc0110s inetbox2mqtt](https://github.com/mc0110/inetbox2mqtt) auf — ihre Protokollforschung, Log-Dateien und Dokumentation waren von unschätzbarem Wert.

Danke auch an **[Marco (@magior)](https://github.com/magior)**, der die Unterstützung der CP Plus C3 beigesteuert und an seiner eigenen Anlage getestet hat (PR #30).

## Rückmeldungen & Tests

Rückmeldungen von allen, die diese Komponente ausprobieren, sind sehr willkommen.

Bitte mit dem eigenen Aufbau testen und mitteilen, wie es läuft — ob alles reibungslos funktioniert oder Probleme auftreten. Einfach ein [Issue](https://github.com/havanti/esphome-truma/issues) mit den Ergebnissen, Fehlerberichten oder Verbesserungsvorschlägen öffnen. Jeder Bericht hilft, dieses Projekt für alle besser zu machen.

Fragen zu Einbau, Kompatibilität oder Konfiguration bitte in den [Discussions](https://github.com/havanti/esphome-truma/discussions/categories/q-a) stellen.

Beiträge sind willkommen. Bitte dafür ein [Issue öffnen](https://github.com/havanti/esphome-truma/issues), siehe [CONTRIBUTING.md](CONTRIBUTING.md).

---

## Lizenz

Dieses Projekt steht unter der GPL-3.0, siehe [LICENSE](LICENSE). Es ist ein Fork von [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) von Fabian Schmidt (ebenfalls GPL-3.0) und wird seit März 2026 von Havanti verändert. Die Änderungen stehen im [CHANGELOG](CHANGELOG.md).

Die Komponente `uart` ist eine angepasste Kopie der gleichnamigen ESPHome-Komponente. Ihre C++-Dateien stehen unter der GPL-3.0, ihre Python-Dateien unter der MIT-Lizenz von ESPHome, siehe [NOTICE](components/uart/NOTICE).

Für die von Havanti geschriebenen GPL-Teile gilt eine Zusatzbedingung nach Abschnitt 7(b) der GPL-3.0: Wer sie weitergibt, auch verändert, muss den Hinweis „Based on esphome-truma by Havanti“ mit Link auf dieses Repository erhalten, siehe [NOTICE](NOTICE).

## Markenhinweis

TRUMA ist eine eingetragene Marke der Truma Gerätetechnik GmbH & Co. KG mit Sitz in Putzbrunn. Dieses Projekt ist eine unabhängige, von der Community getriebene Open-Source-Initiative und steht in keiner Verbindung zur Truma Gerätetechnik GmbH & Co. KG, wird von ihr weder empfohlen noch unterstützt. Die Verwendung des Namens „Truma“ in diesem Repository dient ausschließlich der technischen Identifikation und Kompatibilitätsbeschreibung.

„WireGuard“ und das „WireGuard“-Logo sind eingetragene Marken von Jason A. Donenfeld. Dieses Projekt steht in keiner Verbindung zum WireGuard-Projekt. Der Name bezeichnet nur den ESPHome-Baustein `wireguard` in der Anleitung [Fernzugriff per VPN](REMOTE_ACCESS.md), mehr unter [wireguard.com](https://www.wireguard.com/).

## Haftungsausschluss

Die Nutzung dieses Projekts erfolgt vollständig freiwillig und auf eigene Gefahr.

Diese Software wird „wie besehen“ ohne jegliche ausdrückliche oder stillschweigende Gewährleistung bereitgestellt. Die Autor(en) übernehmen keinerlei Haftung für Schäden an Personen, Eigentum, Fahrzeugen, Heizgeräten oder sonstigen Vermögenswerten, die durch die Nutzung, missbräuchliche Verwendung oder Nichtnutzbarkeit dieser Software oder der hierin enthaltenen Konfigurationen entstehen. Dies schließt unter anderem Schäden ein, die auf fehlerhafte Konfiguration, unerwartetes Geräteverhalten, Software-Fehler oder Hardware-Ausfälle zurückzuführen sind.

Vor der Nutzung einer Automatisierung, die ein Gas- oder Dieselheizgerät steuert, ist sicherzustellen, dass das betreffende Gerät vollständig verstanden wird und alle geltenden Sicherheitsvorschriften eingehalten werden. Neue Konfigurationen immer unter Aufsicht testen.
