# CrowPanel offline regional map

[Download the map pack](https://raw.githubusercontent.com/Yeddo/ascend-fleet-tracker/main/maps/ascend-region.ascmap) and follow the [microSD setup steps](../README.md#optional-offline-map). The pack adds 12,062 road segments and 62 place labels in the existing tracker map region around Port Huron, Ray Community, and western Ontario.

## Data

The map pack contains data from OpenStreetMap contributors under the [Open Database License 1.0](https://www.openstreetmap.org/copyright). The source data snapshot was from December 1, 2026 at 21:42 UTC. The exact query is in [region.overpassql](region.overpassql). To rebuild, open the query in a suitable Overpass client, export its JSON response, then run the generator from the repository folder.

```powershell
python tools/build_region_map.py region.json maps/ascend-region.ascmap --firmware-header firmware/Ascend_Fleet_Tracker/EmbeddedRegionalMap.h
```

AFM1 stores a 12-byte header with the magic, CRC-32, and feature counts, followed by little-endian road and place records. The encoder clips roads to the tracker bounds and simplifies their geometry. Record layouts are defined in [RegionalMapPack.h](../firmware/Ascend_Fleet_Tracker/RegionalMapPack.h). The firmware reads the file at startup and keeps the map data in PSRAM while the tracker runs.

The built-in map uses the same format and bounds, with 3,496 road segments and 22 city and town labels in about 36 KB. It works on the 480×320 ESP32 display and serves as the CrowPanel fallback when the microSD map is unavailable.
