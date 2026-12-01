# Ascend Fleet Tracker

The sketch in [firmware/Ascend_Fleet_Tracker](firmware/Ascend_Fleet_Tracker) defaults to a 480×320 SPI ST7796 display and ESP32 Dev Module. The build script selects the 800×480 Elecrow CrowPanel Advance 7-inch ESP32-S3 dashboard.

## First-time setup

1. Power on the tracker. It shows a temporary network named **Ascend-…**, a network key, and a separate browser password. If the screen has returned to the dashboard, hold **BOOT** for five seconds to open setup again.
2. Join the temporary network on a phone or computer. Open **http://192.168.4.1/settings** and sign in as **admin** with the browser password on the tracker.
3. Under **Wi-Fi**, enter the local network name and password. The tracker tests the connection before it saves the new network.
4. Rejoin the local Wi-Fi on your phone or computer. Open the **ascend-….local** address shown on the tracker or use the IP address beneath it.
5. Open **Settings** and enter a display name and up to eight aircraft registrations. Open **Live** to see feed status and control the display.

Hold **BOOT** for two seconds to show browser access details. Hold it for five seconds to reopen the temporary network and change Wi-Fi. The setup network closes after five minutes when idle and shortly after a successful connection.

## CrowPanel setup

- Use the **CrowPanel Advance 7-inch ESP32-S3**, hardware revision V1.3, V1.4, or V1.5. Select **With Acrylic Case** when ordering. The tracker connects through the built-in 2.4 GHz Wi-Fi. Use a 5 V / 2 A USB power supply for desk use.
- The supplied case pieces provide a protective cover. Elecrow documents rear hanging and fixed mounting holes. For a desk, use an angled tablet stand with a padded cradle and room for the USB cable.
- The board has a microSD (TF) slot for the optional offline map pack. Flight recordings use internal LittleFS.

[Elecrow CrowPanel documentation](https://github.com/Elecrow-RD/CrowPanel-Advance-7-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480)

## Optional offline map

Both displays have a built-in regional map with major roads and place names. The 480×320 display uses that map directly from firmware.

1. Copy [ascend-region.ascmap](maps/ascend-region.ascmap) to the top level of an existing FAT32 microSD card. Keep the filename as shown.
2. With the CrowPanel off, insert the card. On V1.3–V1.5 boards, set the function switches to **MIC & TF Card** (S1 and S0 both set to 1) if they are in a different position.
3. Power on and open **Diagnostics**. The **Map** section reports whether the regional map pack loaded.

The CrowPanel pack adds secondary and tertiary roads and more place names around Port Huron, Ray Community, and the Ontario side of the St. Clair River. More detail appears as you zoom. The map loads into memory at startup. The built-in map is used when the card or map pack is unavailable. The board's expansion connector should be left clear for this configuration.

[Map data and build instructions](maps/README.md) · [Elecrow board and switch documentation](https://media-cdn.elecrow.com/wiki/ESP32_Display-7.0_inch%28Advance_Series%29wiki.html)

## Build and upload on Windows

Install Arduino ESP32 **2.0.17**, ArduinoJson **7.4.3**, and LovyanGFX **1.2.7** using Arduino IDE's board and library managers. From PowerShell in the repository folder, compile with:

```powershell
.\build_crowpanel.ps1
```

With the CrowPanel connected via a USB data cable, set its COM port to compile and upload. Replace `COM7` with the board's actual port.

```powershell
.\build_crowpanel.ps1 -Port COM7
```

The script uses OPI PSRAM for the panel and drawing buffers and a partition profile with space for LittleFS. The default ESP32 build continues to use TFT_eSPI and its existing ST7796 pin configuration.

## Controls

- Tap **Aircraft**, **METAR**, **Winds Aloft**, or **Logbook** to change the information next to the map. The browser logbook has detailed replays and CSV downloads.
- Use **−** and **+** to zoom and drag a zoomed map to pan. **Recenter** returns to the configured aircraft-following or airport view.
- **Light Auto** dims the panel from 10 p.m. through 7 a.m. Eastern time, after the tracker clock synchronizes. Tap the button to cycle to **Light Day** or **Light Dim**.
- Hold **BOOT** for two seconds while the tracker is running to display the local settings address and login.

## Security

- Each device generates its own browser password and uses a separate temporary key for setup Wi-Fi. Wi-Fi changes are accepted only over that protected setup network.
- Browser settings and flight history require Digest authentication. Settings changes also use a per-boot request token. The local web interface uses HTTP. Use it on a trusted network and keep it off the public internet.
- The tracker validates TLS certificates when it connects to ADS-B, METAR, and NOAA Winds Aloft. Feed requests wait for the clock to synchronize.
- Fleet and Wi-Fi settings live on the device. The repository starts with an empty fleet and contains no Wi-Fi credentials.

## Checks

Before installing a newly flashed panel, run first-time setup on the intended Wi-Fi. Confirm that an incorrect Wi-Fi password leaves the setup page available, and that the tracker reconnects and retains settings after a power cycle. Check the address and IP fallback from a phone. On a CrowPanel, test each touch control, verify readability from the intended distance, and check the dimming modes. Use **Diagnostics** to confirm that ADS-B, METAR, and Winds Aloft have each reported a successful fetch.
