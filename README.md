# Poochydex U

**Poochydex U** is a native Wii U port of **Poochydex**, a Pokédex originally built with Angular. The app fetches its data over HTTPS and displays it directly on the console, without a web browser.

> Homebrew project in development. Requires a Wii U running [Aroma](https://aroma.foryour.cafe/) or the [Cemu](https://cemu.info/) emulator.

## Status

| Phase | Description | Status |
|-------|-------------|--------|
| 0 | HTTPS connection (curl + mbedTLS) and JSON parsing in a console | ✅ Done |
| 1 | Pokémon list with graphics (SDL2), icons, and SD card cache | ⏳ Pending |
| 2 | Detail screen: sprite, types, abilities, stats, and Pokédex entry | ⏳ Pending |
| 3 | Generation filters, es/en language, touchscreen, evolution chain | ⏳ Pending |

Right now the app runs a network test: it connects to the internet, downloads the list from the Poochydex API, a species from PokéAPI, and a sprite from imgur, then prints the result of each request.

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

**On Wii U (Aroma):** copy `build/poochydex_u.wuhb` to `SD:/wiiu/apps/` and launch it from the menu. With the Wiiload plugin you can also send it over the network:

```bash
WIILOAD=tcp:<Wii U IP address> wiiload build/poochydex_u.wuhb
```

**On Cemu:** use *File → Load* and select `build/poochydex_u.wuhb`. Networking must be enabled in the emulator.

The console or emulator needs internet access and the **correct date and time**; otherwise HTTPS certificate validation fails.

## Project structure

```
source/
  main.cpp            entry point and main loop
  net/http.{h,cpp}    HTTPS client built on libcurl
data/
  cacert.pem          Mozilla root certificates, embedded in the executable
CMakeLists.txt
```

## Data sources

- [Poochydex API](https://poochy-dex-api-node-js.vercel.app/api/pokemon): Pokémon list and sprites.
- [PokéAPI](https://pokeapi.co/): details for each Pokémon and species.
- Root certificates: [Mozilla bundle published by curl](https://curl.se/docs/caextract.html).

## Disclaimer

Non-commercial fan project, not affiliated with Nintendo, Game Freak, or The Pokémon Company. Pokémon and its names are trademarks of their respective owners.
