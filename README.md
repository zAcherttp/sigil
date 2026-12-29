<h1 align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/wordmark-dark.svg"><img alt="Sigil" src="docs/wordmark-light.svg" width="520"></picture></h1>

A cyber-sigilism tattoo generator you can draw with: a native Mac app written in [Blood](https://github.com/anomalyco/blood) with its `ui` library. Whatever you make is fused into one body with one smooth outline.

![Drawing a sigil in the app](docs/app.png)

<p align="center">
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/link-dark.svg"><img alt="Link" src="docs/link-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/spine-dark.svg"><img alt="Spine" src="docs/spine-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/mask-dark.svg"><img alt="Mask" src="docs/mask-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/heart-dark.svg"><img alt="Heart" src="docs/heart-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/tendril-dark.svg"><img alt="Tendril" src="docs/tendril-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/halo-dark.svg"><img alt="Halo" src="docs/halo-light.svg" width="120"></picture>
</p>

Every drawing on this page, the title included, was made by the app.

You need a Mac and [Blood](https://github.com/anomalyco/blood) 0.0.26.

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood run        # open the forge
blood test --release
```

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/divider-dark.svg"><img alt="" src="docs/divider-light.svg" width="760"></picture></p>

## Draw

| Key | Tool | Drag to |
|---|---|---|
| 1 | Spine | draw a line that Links, Horns, Flames, Ribs or Wire grow out of, live |
| 2 | Blade | cut one clean blade, nothing added |
| 3 | Eye | open a round hole hugged by crescents |
| 4 | Cut | carve a gap (the only thing that can split the piece) |
| 5 | Pull | push the flesh around, preset forms included |
| 6 | Erase | click a mark, or its reflection, to remove it |

Every button shows the stroke it makes, and the spines follow the sliders. **Size** is a percentage you can type, from 5 to 400.

**Mirror** copies every stroke across one axis or two. **Turn** repeats it 3 to 8 times round the centre. They combine.

Start from a form (Link, Spine, Mask, Heart, Tendril, Halo) and draw over it, or press **Clear** for an empty stage. **Flow** sets how far joints web together. **Line** is Solid, Outline or Liquid (moving metal).

![Liquid metal](docs/liquid.png)

**Bind an intention** turns a wish into a sigil: vowels and repeats are struck out, the other letters are traced across a wheel, and the trace grows. Keep it, or burn it.

## Check it as a tattoo

The **Tattoo** tab takes the height on the body in centimetres and marks lines too thin to hold and gaps that could close as ink spreads. **Fix them** thickens the lines and fills the gaps; undo brings the old design back.

The limits start at 0.5 mm lines and 1 mm gaps. Those are only starting points: ask the artist who will do the work.

## Keys

| Key | Does |
|---|---|
| R / M / P | reroll / mutate / replay the growth |
| B / Esc | enter / leave the ritual |
| ⌘Z / ⌘S | undo / save an SVG to `exports/` |

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/divider-dark.svg"><img alt="" src="docs/divider-light.svg" width="760"></picture></p>

## Code

`geo` blades and symmetry · `forms` presets · `grow` tools, and what spines grow · `board` the live picture · `samples` the pictures on the buttons · `check` the tattoo check · `wordmark` the title and rule · `flesh` one closed contour, for SVG · `ink` skins and metal · `fire` fluid and particles · `ritual`, `rite` the ritual · `app` state and screens · `main` the frame loop · `svg` export · `bench` timing

## Speed

- Events only record what changed. The art is worked on once per screen refresh, and not at all when nothing moves.
- The stage is cut into tiles (`board.blood`). A tile is poured again only when the blades that reach it change, and a stroke in hand is poured over a kept copy of everything before it.
- A longer line only changes near its tip, so most of a stroke stays as it was.
- Pixels are computed here and sent as textures, one per tile, so the interface stays small however dense the art is.
- The app asks macOS for user-interactive priority, so other work on the machine does not make the pen lag.

Measure it: `build/sigil --at bench --line liquid` (or `bench-long`), and `--trace on` for frame pacing in a real window.

Without a window: `build/sigil --word "be free" --line liquid --skin void --svg out.svg` (also `--form`, `--seed`, `--mirror`, `--turn`, `--growth`, `--thorns`, `--curl`, `--weight`, `--flow`, `--chaos`). Build it with `blood build -o build/sigil`.
