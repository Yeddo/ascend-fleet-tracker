# Ascend Fleet Tracker

The default sketch targets the existing 480×320 SPI ST7796 display and ESP32 Dev Module. The build script selects the 800×480 Elecrow CrowPanel Advance 7-inch ESP32-S3 dashboard.

## CrowPanel setup

- Use the **CrowPanel Advance 7-inch ESP32-S3**, hardware revision V1.3, V1.4, or V1.5. Select **With Acrylic Case** when ordering. The tracker connects through the built-in 2.4 GHz Wi-Fi. Use a 5 V / 2 A USB power supply for desk use.
- The supplied case pieces provide a protective cover. Elecrow documents rear hanging and fixed mounting holes. For a desk, use an angled tablet stand with a padded cradle and room for the USB cable.
- The board has a microSD (TF) slot. The tracker draws its regional basemap and airport detail from flash and stores flight recordings in internal LittleFS. It works without removable storage.

[Elecrow CrowPanel documentation](https://github.com/Elecrow-RD/CrowPanel-Advance-7-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480)

## Build and upload on Windows

Install Arduino ESP32 **2.0.17**, ArduinoJson **7.4.3**, and LovyanGFX **1.2.7** using Arduino IDE's board and library managers. From PowerShell in the sketch folder, compile with:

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
