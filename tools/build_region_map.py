"""Build the optional CrowPanel map pack from a small OpenStreetMap extract."""

import argparse
import binascii
import json
import math
from pathlib import Path
import struct
import unicodedata

WEST, EAST, SOUTH, NORTH = -83.32440338, -81.97559662, 42.6, 43.32
ROADS = {"tertiary": 0, "secondary": 1, "primary": 2, "trunk": 3, "motorway": 4}
PLACES = {"city": 0, "town": 1, "village": 2}
HEADER = struct.Struct("<4sIHH")
ROAD = struct.Struct("<HHHHBx")
PLACE = struct.Struct("<HHB29s")


def position(node):
    x = (node["lon"] - WEST) / (EAST - WEST)
    y = (NORTH - node["lat"]) / (NORTH - SOUTH)
    return x, y


def clip_segment(first, second):
    """Trim a line to the map rectangle before encoding its endpoints."""
    x, y = first
    dx, dy = second[0] - x, second[1] - y
    enter, leave = 0.0, 1.0
    for slope, distance in ((-dx, x), (dx, 1 - x), (-dy, y), (dy, 1 - y)):
        if slope == 0:
            if distance < 0:
                return None
            continue
        at = distance / slope
        if slope < 0:
            enter = max(enter, at)
        else:
            leave = min(leave, at)
        if enter > leave:
            return None
    return x + dx * enter, y + dy * enter, x + dx * leave, y + dy * leave


def distance_to_segment(point, first, last):
    dx, dy = last[0] - first[0], last[1] - first[1]
    x, y = point[0] - first[0], point[1] - first[1]
    squared = dx * dx + dy * dy
    fraction = min(1, max(0, (x * dx + y * dy) / squared)) if squared else 0
    return math.hypot(x - fraction * dx, y - fraction * dy)


def simplify(points, tolerance=0.00019):
    if len(points) < 3:
        return points
    retained = {0, len(points) - 1}
    ranges = [(0, len(points) - 1)]
    while ranges:
        first, last = ranges.pop()
        farthest, distance = -1, tolerance
        for index in range(first + 1, last):
            spacing = distance_to_segment(points[index], points[first], points[last])
            if spacing > distance:
                farthest, distance = index, spacing
        if farthest >= 0:
            retained.add(farthest)
            ranges.extend(((first, farthest), (farthest, last)))
    return [points[index] for index in sorted(retained)]


def coordinate(value):
    return max(0, min(65535, round(value * 65535)))


def encode_map(data):
    if data.get("remark"):
        raise ValueError(data["remark"])
    roads, places = set(), set()
    for feature in data["elements"]:
        tags = feature.get("tags", {})
        if feature["type"] == "way" and tags.get("highway") in ROADS:
            points = simplify([position(node) for node in feature.get("geometry", [])])
            for first, second in zip(points, points[1:]):
                segment = clip_segment(first, second)
                if segment:
                    x1, y1, x2, y2 = map(coordinate, segment)
                    if (x1, y1) != (x2, y2):
                        roads.add((ROADS[tags["highway"]], *sorted(((x1, y1), (x2, y2)))))
        elif feature["type"] == "node" and tags.get("place") in PLACES:
            x, y = position(feature)
            name = tags.get("name:en", tags.get("name", ""))
            name = name.removesuffix(" Charter Township").removesuffix(" Township")
            name = unicodedata.normalize("NFKD", name)
            name = name.encode("ascii", errors="ignore")[:28]
            if 0 <= x <= 1 and 0 <= y <= 1 and name and all(32 <= char < 127 for char in name):
                places.add((PLACES[tags["place"]], name, coordinate(x), coordinate(y)))

    if not roads or len(roads) > 32000 or len(places) > 1024:
        raise ValueError("Extract falls outside the firmware's regional map limits.")
    payload = b"".join(ROAD.pack(*first, *second, kind) for kind, first, second in sorted(roads))
    payload += b"".join(PLACE.pack(x, y, kind, name) for kind, name, x, y in sorted(places))
    header = HEADER.pack(b"AFM1", binascii.crc32(payload), len(roads), len(places))
    return header + payload, len(roads), len(places)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("extract", type=Path, help="OpenStreetMap extract in Overpass JSON format")
    parser.add_argument("output", type=Path, help="Destination for ascend-region.ascmap")
    args = parser.parse_args()
    packed, roads, places = encode_map(json.loads(args.extract.read_text(encoding="utf-8")))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(packed)
    print(f"{len(packed):,} bytes, {roads:,} road segments, {places} place labels")


if __name__ == "__main__":
    main()
