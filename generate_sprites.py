#!/usr/bin/env python3
"""Generate simple sprite placeholder files for Kingdom Builder"""

from pathlib import Path

# Create placeholder sprite files with color info
sprites = {
    'hut.png': (139, 90, 43),           # Brown
    'gatherer.png': (100, 149, 237),    # Blue  
    'campfire.png': (255, 140, 0),      # Orange
    'road.png': (160, 160, 160),        # Gray
    'mine.png': (128, 128, 128),        # Dark gray
    'tavern.png': (153, 76, 0),         # Dark brown
    'workshop.png': (70, 70, 70),       # Very dark gray
    'smelter.png': (200, 100, 0),       # Orange-brown
    'tree.png': (34, 139, 34),          # Forest green
    'rock.png': (107, 107, 107),        # Dim gray
    'villager.png': (255, 200, 100),    # Tan
}

sprites_dir = Path('assets/sprites')
sprites_dir.mkdir(parents=True, exist_ok=True)

for name, (r, g, b) in sprites.items():
    path = sprites_dir / name
    path.write_text(f"SPRITE_PLACEHOLDER: {name}\nColor: RGB({r},{g},{b})\nSize: 32x32\n")
    print(f"Created: {path}")

print("All sprite placeholders created!")
