<h1 align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/wordmark-dark.svg"><img alt="Sigil" src="docs/wordmark-light.svg" width="520"></picture></h1>

A cyber-sigilism tattoo generator you can draw with: a native app for Mac and Windows, written in [Blood](https://github.com/anomalyco/blood) with its `ui` library. Whatever you make is fused into one body with one smooth outline.

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/wing-dark.svg"><img alt="An angel wing" src="docs/wing-light.svg" width="680"></picture></p>

## Your shape, not the machine's

<p align="center"><img alt="One drawn shape becomes a whole tattoo in five strokes" src="docs/growing.gif" width="400"></p>

There is no image model in it: no training data and no prompts. You draw one small shape, an *atom*, then draw lines, and the **Yours** brush builds the piece from that shape alone. The tool does the repeating, mirroring and joining; the drawing is the artist's.

![A chimera in the app: a tendril with arms](docs/app.png)

<p align="center">
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/link-dark.svg"><img alt="Link" src="docs/link-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/spine-dark.svg"><img alt="Spine" src="docs/spine-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/mask-dark.svg"><img alt="Mask" src="docs/mask-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/heart-dark.svg"><img alt="Heart" src="docs/heart-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/tendril-dark.svg"><img alt="Tendril" src="docs/tendril-light.svg" width="120"></picture>
<picture><source media="(prefers-color-scheme: dark)" srcset="docs/halo-dark.svg"><img alt="Halo" src="docs/halo-light.svg" width="120"></picture>
</p>

Every drawing on this page, the title included, was made by the app.

## Run it

Close the window, or press Ctrl+C, to stop it. Nothing is installed.

**Windows 10 or 11**, in PowerShell:

```powershell
irm https://github.com/zAcherttp/sigil/releases/latest/download/sigil.exe -OutFile $env:TEMP\sigil.exe; & $env:TEMP\sigil.exe
```

**Mac**, with [Blood](https://github.com/anomalyco/blood) 0.0.26:

```sh
git clone https://github.com/zAcherttp/sigil && cd sigil
~/.blood/bin/blood run --release
```

`blood test --release` runs the tests. Building on Windows takes more setup: [the workflow](.github/workflows/windows.yml) that makes `sigil.exe` has every step.

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/divider-dark.svg"><img alt="" src="docs/divider-light.svg" width="760"></picture></p>

## Draw

| Key | Tool | Drag to |
|---|---|---|
| 1 | Spine | draw a line that Links, Horns, Flames, Ribs, Wire or your own atoms grow out of, live |
| 2 | Blade | cut one clean blade, nothing added |
| 3 | Eye | open a round hole hugged by crescents |
| 4 | Cut | carve a gap (the only thing that can split the piece) |
| 5 | Pull | push the flesh around, preset forms included |
| 6 | Erase | click a mark, or its reflection, to remove it |

Every button shows the stroke it makes, and the spines follow the sliders. **Size** is a percentage you can type, from 5 to 400.

**Mirror** copies every stroke across one axis or two. **Turn** repeats it 3 to 8 times round the centre. They combine.

Start from a form (Link, Spine, Mask, Heart, Tendril, Halo, Wing) and draw over it, or press **Clear** for an empty stage. Forms start out spare, with a few strong lines; **Growth** fills them in. **Flow** sets how far joints web together. **Line** is Liquid (shaded metal, the default), Outline or Solid.

**Bodies.** A form is not always an upright mirror. Its two sides can be grown from different seeds, its spine can bend into a serpent or a crescent, it can be crossed with another form, and any of these can turn about a centre. **Reroll** deals a new body each time until you pick one yourself; **Mutate** keeps the body and changes the ornament.

<p align="center"><img src="docs/bodies.png" width="760" alt="Eight bodies: uneven, serpent, crescent, chimera and turning ones"></p>

**Bind words** turns your words into a sigil. Vowels and repeats are struck out; the letters that are left break apart and share one spine, first letter at the top, which the words themselves mirror, bend or set turning. They are really in there: watch them light up in order. The same words always make the same sigil, and your own atoms grow on it. **Reroll** binds them another way, **Mutate** changes only the ornament, and **Undo** goes back. Keep it, or burn it.

<p align="center"><img src="docs/bind.gif" width="560" alt="The words nothing can hold me, typed in metal, breaking into one sigil, then glowing inside it"></p>

**Sign your name** and your signature becomes the sigil. Your own line is the bones: horns grow from its high and low points and its ends run on into needles. It is first bound as you wrote it; **Reroll** stands it on end and mirrors, bends or turns it until only you know it is there. It writes itself again in red so you can see where.

**Load SVG** uses a file in place of your pen: a signature, a logo, or something Sigil saved. Drawn lines are used as they are, and filled shapes are worn down to the lines in their middle. **Feed it back** does the same with the sign on screen, so it grows out of itself, as many times as you like.

<p align="center"><img src="docs/sign.gif" width="560" alt="A signature written in metal, breaking into a sigil, then bent into a serpent with the signature still glowing inside it"></p>

**Your atoms** (Atoms tab): draw up to three small shapes, each from the root up. Each saves when you lift the pen. The **Yours** brush grows only them; every other brush and form uses them for its thorns. They are kept in `~/Library/Application Support/Sigil`.

**Skin tone** (Style tab): the ten tones of the [Monk Skin Tone scale](https://skintone.google), all shown the same size. **Random tone** deals all ten before any repeats, and each launch has a random one ready, so none is the default.

## Take it to the body

**On your own photo** (Tattoo tab): choose a photo, or the drawn demo arm in any skin tone, and the art is inked into it, so the skin's light and texture show through. Draw a line down the muscle and the art lies along it; **Wrap round limb** curves it away at the sides. You can keep drawing on it there. The photo never leaves your Mac, and only ends up in a picture or clip if you save one.

**Stencil:** a PDF at true size, split across A4 or Letter pages with marks to line them up and a 5 cm ruler to check the print. It can be outlined, filled or flipped. It always prints flat, without the bend from the photo.

**Picture and clip:** a PNG of the stage, or a 1080 × 1350 video of the piece growing stroke by stroke.

### Will it hold?

The **Tattoo** tab takes the height on the body in centimetres and marks lines too thin to hold and gaps that could close as ink spreads. **Fix them** thickens the lines and fills the gaps; undo brings the old design back.

The limits start at 0.5 mm lines and 1 mm gaps. Those are only starting points: ask the artist who will do the work.

## Keys

| Key | Does |
|---|---|
| R / M / P | break the bones into a new design / a new version of this one / replay the growth |
| B / N / Esc | bind words / sign your name / leave |
| F | in the ritual: feed the sign back into itself |
| ⌘Z / ⌘S (Ctrl on Windows) | undo / save an SVG |

<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="docs/divider-dark.svg"><img alt="" src="docs/divider-light.svg" width="760"></picture></p>

## Code

| Folder | Holds |
|---|---|
| `src/art` | the art itself: `geo` blades and symmetry, `forms`, `body` plans, `grow` tools and spines, `flesh` one closed contour, `check` the tattoo check, `lay` placing on a body, `own` drawn thorns, `sign` signatures, `bones` the lines inside a shape, `letters` Roman capitals, `wordmark` |
| `src/live` | what moves on screen: `board` the tiles, `ink` skins and metal, `crack` how one design breaks into the next, `photo`, `fire` |
| `src/save` | files: `svg`, `stencil`, `reel`, and `load` reading SVG, `demo` the film above |
| `src/app` | state and screens: `app`, `samples` on the buttons, `ritual` and `rite`, `main`, `bench` |
| `src/os` | what the system does for us, once for macOS and once for Windows: photos, PNG, video and file dialogs |
| `tests`, `scripts`, `docs` | tests, offscreen renders, and the pictures on this page |

## Speed

- Events only record what changed. The art is worked on once per screen refresh, and not at all when nothing moves.
- The stage is cut into tiles (`src/live/board.blood`). A tile is poured again only when the blades that reach it change, and a stroke in hand is poured over a kept copy of everything before it.
- A longer line only changes near its tip, so most of a stroke stays as it was.
- Pixels are computed here and sent as textures, one per tile, so the interface stays small however dense the art is.
- The app asks the system for more priority, so other work on the machine does not make the pen lag.

Measure it: `build/sigil --at bench --line liquid` (or `bench-long`), and `--trace on` for frame pacing in a real window.

Without a window: `build/sigil --word "be free" --line liquid --skin void --svg out.svg` (also `--form`, `--seed`, `--mirror`, `--turn`, `--growth`, `--thorns`, `--curl`, `--weight`, `--flow`, `--chaos`). Build it with `blood build -o build/sigil`.

## Licence

[MIT](LICENSE)
