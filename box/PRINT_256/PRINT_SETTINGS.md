# How to print the P4 LED box (PETG)

Four parts, **one part per plate**. Don't rotate or scale them: they already lie the right way.

| File | Size on the bed (mm) | Brim |
|---|---|---|
| `1_p4_shell_left.stl` | 133 x 138 | 8 mm, outside only |
| `2_p4_shell_right.stl` | 133 x 138 | 8 mm, outside only |
| `3_p4_bezel_left.stl` | 163 x 138, 3 mm thick | 5 mm, outside **and** inside |
| `4_p4_bezel_right.stl` | 103 x 138, 3 mm thick | 5 mm, outside **and** inside |

Print `2_p4_shell_right.stl` first and check the parts fit before printing the rest.

## Settings (any slicer)

Start from your printer's normal 0.2 mm profile and the generic PETG filament profile, then change these:

| Setting | Value | Why |
|---|---|---|
| Build plate | Textured PEI, washed with dish soap and dried | PETG grips it well. On smooth PEI, use glue stick or PETG can tear the surface |
| Bed temperature | 80 °C first layer, 75 °C after | Keeps the corners stuck down |
| Nozzle temperature | 250 °C (255 °C first layer) | |
| Part cooling fan | Off for the first 3 layers, then 10 to 30 % | Less cooling, less shrinking, less warping |
| Fan for overhangs and bridges | 60 % | |
| First layer speed | 30 mm/s | |
| Layer height | 0.2 mm | |
| Walls | 4 | |
| Top and bottom layers | 5 | |
| Infill | 15 %, gyroid | Gyroid pulls less than grid or lines |
| Supports | **Off** | The box is designed to print without them |
| Brim | See the table above | |
| Elephant foot compensation | 0.15 mm | |

## Avoid warping

- Keep the printer away from fans, air conditioning and open windows. If it has a cover or enclosure, use it.
- Let the part cool on the plate before removing it.
- If a corner still starts to lift during the first layers, stop and add glue stick, or raise the bed to 85 °C.

## Already printed a warped bezel?

The screws pull a slightly warped bezel flat. If it is badly bent, put it in very hot water (about 85 °C, just off the boil) for 30 seconds, then press it flat between two flat boards until it cools. Be careful: the water can burn.

## Bambu Studio presets

`BambuStudio_presets/` has a process and a filament preset based on the Bambu A1 and Generic PETG profiles: **File > Import > Import Configs**, then pick both `.json` files. They have not been tested in Bambu Studio; if the import fails, enter the values from the table above by hand.
