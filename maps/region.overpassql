[out:json][timeout:25];
(
  way["highway"~"^(motorway|trunk|primary|secondary|tertiary)$"](42.60,-83.325,43.32,-81.975);
  node["place"~"^(city|town|village)$"]["name"](42.60,-83.325,43.32,-81.975);
);
out geom;
