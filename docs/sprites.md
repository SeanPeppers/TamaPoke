# Sprites

`assets/sprites/` has the animations, habitats and thumbnails of the game, ready to pack. The
scripts in `tools/sprites/` make them, so do not edit them by hand.

| File | Made by | What it is |
|---|---|---|
| `pNNN.bin`, `psNNN.bin` (shiny) | `pack_pmd.py` | animations of one Pokemon, from [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab) |
| `bgN.bin` | `make_scenes.py` | habitats, drawn by the script |
| `thumbs.bin` | `make_thumbs.py` | 40x40 pictures for the Pokedex |

```
python3 tools/sprites/pack_pmd.py 7 25              # download and pack numbers 7 and 25
python3 tools/sprites/make_thumbs.py
python3 tools/sprites/make_scenes.py assets/sprites
```

The header of each script describes its file format. `compress_sprites.py` shrinks all the
files from 139 MB to 4 MB when the board or desktop version is built.
