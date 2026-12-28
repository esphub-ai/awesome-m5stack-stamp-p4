# M5Stack Stamp-P4 projects

[Stamp-P4X Hello World](projects/stamp-p4x-hello/) turns a browser into a control panel for GPIO18. Try **Off**, **On** and **Blink** without connecting a display or LED. The page reads the pin level back from the board and shows the rising edge count and uptime.

[![Stamp-P4X Hello World browser preview with G18 high](projects/stamp-p4x-hello/images/cover.png)](projects/stamp-p4x-hello/)

*The preview uses the firmware's web page with simulated GPIO.*

## Supported Boards

| Board ID | Required hardware | SoC | Flash | PSRAM |
|---|---|---|---|---|
| `m5stack/stamp-p4x` | [Stamp-P4X (S013-X)](https://docs.m5stack.com/en/core/Stamp-P4X) + [Stamp-AddOn C6 For P4 (A172)](https://docs.m5stack.com/en/stamp/Stamp-AddOn_C6_For_P4) | ESP32-P4 rev. 3.x | 16 MiB | 32 MiB |

The bare P4X has no radio. The C6 provides 2.4 GHz Wi-Fi 6 and needs compatible ESP-Hosted firmware. This app runs on the P4X and leaves the C6 firmware intact. The original Stamp-P4 (S013) uses a different chip revision.

## Projects (1)

| Project | Slug | Board | EspHub project ID |
|---|---|---|---|
| [Stamp-P4X Hello World](projects/stamp-p4x-hello/) | stamp-p4x-hello | m5stack/stamp-p4x | `bfa11933-7d15-4092-8a0c-3f0cbc942c9c` |

## Try it on EspHub

1. Attach the C6 with power disconnected. Leave G18 free. Use a USB data cable to provision the P4X in [EspHub](https://esphub.ai) with the **Stamp-P4X + C6** Launcher and a 2.4 GHz network.
2. Install **Stamp-P4X Hello World** on that device. Sign in as its owner and open its device URL (`https://<device-slug>.esphub.sh/`). The page uses the EspHub tunnel and requires internet access.
3. **On** drives G18 high (3.3 V). **Blink** alternates high and low every half second. **Off** drives it low. The board starts low after every restart. Closing the page leaves the last mode running.

For a visible light, disconnect power and wire **G18 → 1 kΩ resistor → LED anode (+)** and **LED cathode (−) → GND**. Use a low-current red LED. Keep other drivers and 5 V signals off G18.

## Build the EspHub app

Use Node.js 24, a host C compiler and an ESP-IDF v5.5.4 shell. The build script fetches the EspHub SDK pinned in [sdk.version](sdk.version).

```sh
npm run validate
npm test
python3 scripts/build.py --project stamp-p4x-hello --out dist
cd dist/stamp-p4x-hello/m5stack_stamp-p4x
sha256sum -c app.sha256
```

Install the resulting `app.bin` through EspHub on a provisioned P4X. It contains only the application. Flashing it at offset zero would overwrite the bootloader.

The A172 uses 4-bit SDIO on the P4X. EN is GPIO42, CLK is GPIO43, CMD is GPIO44 and D0–D3 are GPIO45–48. G18 is independent of that bus.

## Return to EspHub Bootloader

Send `bootloader_enter` from EspHub while the device is online. The example needs no physical button.
