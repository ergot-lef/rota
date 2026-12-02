# Rota

*[Version française](README.fr.md)*

A 2026-style *Plague Inc.*-like for the **PS Vita** (homebrew, vita2d). You are the chaos: a randomly drawn strain (virus, rogue AI, crazy crypto, rumour, bank run) spreads across the real world map while the world tries to stop you. On top of that sits an *AdVenture Capitalist*-style idle layer: chaos generators with racing progress bars, milestones, managers and prestige between runs.

> Prototype v0.1. All events and companies are fictional parodies. The in-game text is in French.

## What's in v0.1

- **Real world map**: 173 countries, spread over land borders, flights (animated planes) and undersea cables.
- **5 random strains**, with a possible **cascade** (a second crisis kicks in when panic rises).
- **Global response**: detection, then a deliberately fuzzy gauge, then a cure that grows stronger over time.
- **12 mutations** across three branches: spread, stealth, effects.
- **5 chaos generators**: tap to run cycles, milestones at 25/50/100… (×2 speed), managers to automate, buy ×1/×10/×100.
- **Generated news** from 36 fill-in headline templates, with a scrolling ticker and "FLASH SPÉCIAL" breaking news.
- **Plot-twist cards**, one every 30 days.
- **Live-generated music** (no sound files): a dread drone, bass and arpeggios whose tempo follows panic, a heartbeat then ticking as the response nears, sound effects.
- **Rising tension**: an (unreliable) countdown to the global response, alerts at 25/50/75/90%, a red vignette pulsing with the heartbeat.
- **Prestige**: legacies earned at the end of a run (+5% chaos each), plus an underground network that produces while you're away (saved in `ux0:data/rota/`).

## Controls

| Action | Input |
| --- | --- |
| Everything | Touch screen |
| Switch tab (Map / Generators / Evolution) | L / R |
| Pause | START |
| Confirm (title, flash, end) | Cross |

## Build

You need the [VitaSDK](https://vitasdk.org) with vita2d (vdpm packages).

```sh
export VITASDK=/usr/local/vitasdk
./build.sh            # produces build/rota.vpk
```

Or push the repository to GitHub: the `.github/workflows/build.yml` workflow builds the `.vpk` in the `vitasdk/vitasdk` Docker image and uploads it as a downloadable artifact.

## Install on the Vita

The latest build is always available here: [rota.vpk](https://github.com/ergot-lef/rota/releases/download/dev/rota.vpk).

Copy `rota.vpk` to the console (VitaShell, FTP or USB) and install it from VitaShell.

## Regenerate the map and countries

```sh
cd tools && npm install
node genvita.mjs .                       # writes map.svg and pays_data.h
mv pays_data.h ../src/
rsvg-convert map.svg -o ../assets/map.png
```

## Layout

- `src/main.c`: game loop, simulation, rendering, screens
- `src/contenu.h`: strains, mutations, generators, headline bank (add content here)
- `src/pays_data.h`: generated data (countries, map points, neighbours)
- `assets/`: pre-rendered 960×544 map and the Inter font (OFL licence, see `font-OFL.txt`)

## Credits

Map data: Natural Earth via [world-atlas](https://github.com/topojson/world-atlas). Font: [Inter](https://github.com/rsms/inter) (SIL OFL 1.1).
