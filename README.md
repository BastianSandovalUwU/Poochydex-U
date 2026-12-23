# Poochydex U

**Poochydex U** is a native Wii U port of **Poochydex**, a Pokédex originally built with Angular. The app fetches its data over HTTPS and displays it directly on the console, without a web browser.

> Homebrew project in development. Requires a Wii U running [Aroma](https://aroma.foryour.cafe/) or the [Cemu](https://cemu.info/) emulator.

## Download

You need a Wii U with [Aroma](https://aroma.foryour.cafe/), an internet connection, and the **correct date and time** on the console. With a wrong date, the app cannot connect.

1. Download `poochydex_u.wuhb` from the [releases page](https://github.com/BastianSandovalUwU/Poochydex-U/releases).
2. Copy it to the `wiiu/apps/` folder of your SD card.
3. Open **Poochydex U** from the Wii U Menu.

**To update**, replace the file with the new one. What the app has saved is kept.

**To uninstall**, delete the file, and also the `poochydex` folder of the SD card.

It also works in the [Cemu](https://cemu.info/) emulator: see [Running](#running).

## Status

| Phase | Description | Status |
|-------|-------------|--------|
| 0 | HTTPS connection (curl + mbedTLS) and JSON parsing in a console | ✅ Done |
| 1 | Pokémon list with graphics (SDL2), icons, and SD card cache | ✅ Done |
| 2 | Detail screen: Home model, shiny, types, abilities, stats, and Pokédex entry | ✅ Done |
| 3 | Spanish / English toggle | ✅ Done |
| 3 | Generation and form filters | ✅ Done |
| 3 | Touchscreen | ✅ Done |
| 3 | Dual screen | ✅ Done |
| 3 | Evolution chain | ✅ Done |
| 3 | Wiimote, Classic Controller, and Pro Controller | ✅ Works in Cemu, real hardware pending |

The app opens on the list of all 1025 Pokémon, and each one has its own detail screen. The filters reduce the list to some generations, and add the Alola, Galar, Paldea, Hisui, Gigantamax, and Mega forms to it. The detail screen also shows the evolution family, with what each one needs to evolve, and the other forms of the Pokémon. It has the Pokédex entries of all the games, and it plays the cry of each Pokémon when it is shown. Everything is saved on the SD card (`SD:/poochydex/`), so what has already been seen loads right away and also works offline.

A quiet song plays in the background, and it goes down while a cry plays. Y in the list stops it and plays it again, and the choice is remembered. To hear your own music instead, save it as `music.ogg` (Ogg Vorbis) or `music.mp3` in `SD:/poochydex/`, up to 20 MB.

The list is on the GamePad, and the TV shows the detail of the selected Pokémon. The − button changes to the same picture on both screens, and back.

It starts in Spanish. The + button switches between Spanish and English at any time. Both choices are remembered.

| Control | In the list | In the filters | In the detail screen |
|---------|-------------|----------------|----------------------|
| D-pad / left stick | Move the selection | Move between the filters | Left / right: previous / next Pokémon. Down, only on the D-pad: choose the game of the Pokédex entry. With the evolutions, the forms, or the games open, move between them |
| L / R | Previous / next page | | L: old cry; again, the current one |
| A | Open the selected Pokémon | Mark or unmark the filter | Show the evolutions; there and in the forms, open the selected one; in the games, go back to the detail |
| B | | Close the filters | Close the evolutions, the forms, or the games; back to the list |
| X | Open the filters | Close the filters | Next picture: Home model, shiny, Sugimori, Global Link |
| Y | Stop / play the music; try again after a connection error | Remove all the filters | Show or hide the other forms; try again after a connection error |
| ZL / ZR | | | Previous / next Pokémon |
| − | TV: detail / same picture | TV: detail / same picture | TV: detail / same picture |
| + | Spanish / English | Spanish / English | Spanish / English |
| HOME | Exit | Exit | Exit |

The Pro Controller and the Classic Controller have the same buttons as the GamePad. The Wiimote is held upright, and only these are different:

| GamePad | Wiimote | With the Nunchuk |
|---------|---------|------------------|
| X | 1 | |
| Y | 2 | |
| L / R | B + D-pad up / down. For the cry, only D-pad up | C / Z, except for the cry |
| ZL / ZR | D-pad left / right | C / Z |
| Left stick | | Stick |

Up to four of them work at the same time as the GamePad, and the names of the buttons on the screen are the ones of the last controller used. To play looking only at the TV, press −.

Everything can also be done on the touchscreen of the GamePad, except exiting:

| Gesture | In the list | In the filters | In the detail screen |
|---------|-------------|----------------|----------------------|
| Tap | Open that Pokémon | Mark or unmark that filter; outside the panel, close it | On the picture: next picture. On the speaker: cry. On the Pokédex entry: choose its game. On an evolution or a form: open it |
| Drag up or down | Move the list. The bar on the right goes through it faster | | |
| Swipe left / right | | | Next / previous Pokémon |

The controls at the bottom that look like buttons can be tapped too.

## Requirements

- [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `wiiu-dev` group (devkitPPC, wut, Wii U CMake).
- Libraries:
  ```bash
  sudo dkp-pacman -S wiiu-curl wiiu-mbedtls wiiu-sdl2 wiiu-sdl2_image wiiu-sdl2_ttf ppc-jansson
  ```
- CMake 3.13 or newer.

## Building

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITPPC=/opt/devkitpro/devkitPPC

cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/WiiU.cmake
cmake --build build
```

This produces `build/poochydex_u.wuhb`.

## Running

**On Wii U (Aroma):** copy `build/poochydex_u.wuhb` to `SD:/wiiu/apps/`, as in [Download](#download). With the Wiiload plugin you can also send it over the network:

```bash
WIILOAD=tcp:<Wii U IP address> wiiload build/poochydex_u.wuhb
```

**On Cemu:** use *File → Load* and select `poochydex_u.wuhb`: the downloaded one, or the one in `build/`. Networking must be enabled in the emulator, and a *Wii U GamePad* must be set up in *Options → Input settings*. The main window shows the TV: turn on *Options → Separate GamePad view* to have the GamePad in another one, where the left mouse button works as a finger on the touchscreen. The other controllers are added in the same *Input settings*, as controller 2 and the following ones.

The console or emulator needs internet access and the **correct date and time**; otherwise HTTPS certificate validation fails.

## Project structure

```
source/
  main.cpp            entry point and main loop
  api/                Poochydex API and PokéAPI: requests, parsing, and background loading
  audio/              decoding and playing sounds
  cache/              files saved on the SD card
  gfx/                SDL2 windows of both screens, text, shapes, and background image loading
  input/              buttons of all the controllers, and touchscreen
  localization/       on-screen texts and official names, in Spanish and English
  net/                internet connection and HTTPS client built on libcurl
  platform/           worker thread priority
  ui/                 list, filters, detail, and TV screens, and their components
assets/
  icon.png            icon of the Wii U Menu, the same drawing as the web app
  splash_*.png        what each screen shows while the app loads
data/
  cacert.pem          Mozilla root certificates, embedded in the executable
third_party/
  stb_vorbis.c, dr_mp3.h  audio decoders
CMakeLists.txt
LICENSE                   MIT License, for the code of this project
THIRD_PARTY_LICENSES.txt  licenses of the libraries inside the app
```

## Data sources

- [Poochydex API](https://poochy-dex-api-node-js.vercel.app/api/pokemon): list of Pokémon and of their alternate forms, and their sprites.
- [PokéAPI](https://pokeapi.co/): details for each Pokémon and species, the evolution families, the cries, the shiny models from #494 on, and the types and sprites that the Poochydex API lacks for the alternate forms.
- Root certificates: [Mozilla bundle published by curl](https://curl.se/docs/caextract.html).

## License

The code of this project is under the [MIT License](LICENSE). It does not cover the Pokémon names, characters, and images, including the icon of the app, which belong to their owners.

The app also includes other people's software, like curl, SDL, and FreeType. Their licenses are in [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt), which is also published with each release. The song is [Lofi Hip Hop Loop](https://opengameart.org/node/94031), by omfgdude, in the public domain (CC0).

## Disclaimer

Non-commercial fan project, not affiliated with Nintendo, Game Freak, or The Pokémon Company. Pokémon and its names are trademarks of their respective owners.
