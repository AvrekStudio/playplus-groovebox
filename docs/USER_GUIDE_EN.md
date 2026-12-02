# Avrek OS: user guide

Avrek OS is an unofficial firmware for the Polyend Play+. It is a patch of the official firmware 1.3.0.
At power-on, it shows a menu where you choose between **guest firmwares** (other instruments that run on the
Play+) and the **original Play+**.

Use at your own risk. Not affiliated with Polyend.

## Install

1. Copy `PlayPlus_AvrekOS.ppf` to the `/Firmware` folder of the SD card.
2. Install it like any official update.

## The power-on menu

- **Navigate:** turn the encoder, then click it to choose. You can also tap a pad in the first row.
- The cursor starts on your last choice.

| Entry | What it does |
|---|---|
| `NAME` (one per `.pgi`) | Starts that guest firmware |
| Boucle de test | Test sound loop |
| Play+ d'origine | The normal Play+, until the next reboot |
| Mise a jour du firmware | Installs a `PlayPlus*.ppf` from `/Firmware` (Avrek OS, official or another one) |
| Toucher potards | Knob touch detection, on (`actif`) or off (`coupe`) |
| DIRT | Original DIRT engine, or the CHIP synth (needs `/Synths/CHIP.psyn`) |
| Valeurs de debug | Shows (`affichees`) or hides (`masquees`) the technical values on the screen sides |
| DMA ecran | Faster screen transfer for guests (off by default) |

Settings are saved in `/avrek.txt` on the SD card.

## Guest firmwares

- Put each guest file (`NAME.pgi`) in `/Guests/`. It appears in the menu automatically.
- Each guest keeps its files in `/Guests/NAME/`: saves, and an optional `map.json` with the control mapping.
- **Back to the menu:** hold **Shift + encoder click** for 2 seconds. The Play+ reboots to the menu.
- **Power off:** hold the power button, as usual.

## Good to know

- **Avoid bright full-screen images in guests.** The Play+ screen can go black if a guest fills the screen with a
  light colour, and a weak USB power bank may make this worse. Dark backgrounds work.
- **Back to stock:** put the official `PlayPlus_v1.3.0.ppf` in `/Firmware` and install it from
  "Mise a jour du firmware". Avrek OS is then gone.
- **PO12 guest:** colours can be changed in `/Guests/PO12/couleurs.txt`. Write 3 lines `RRGGBB`: background,
  segment off, segment on.

## Source

https://github.com/AvrekStudio/playplus-groovebox (the menu and docs are mostly in French).
