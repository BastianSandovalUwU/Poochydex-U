# Poochydex U

Native Wii U port of the Poochydex web app (Angular). C++17 homebrew built with devkitPPC + wut, packaged as a `.wuhb`.

**Read [PLAN.md](PLAN.md) first:** it holds the full project context (origin, analysis of the Angular app, decisions and their reasons, Phase 0 results, detailed next steps).

## Workflow

- **Build after every change.** The user tests the generated `.wuhb` directly in Cemu, so every change must end with a successful build:
  ```bash
  export DEVKITPRO=/opt/devkitpro DEVKITPPC=/opt/devkitpro/devkitPPC
  # Only on first run or when CMakeLists.txt changed:
  cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/WiiU.cmake
  cmake --build build
  ```
  Output: `build/poochydex_u.wuhb`. The build must finish with no errors **and no warnings**.
- Work in stages: analyze, propose a plan, agree on where to start, and only then write code.
- The user handles git: do not commit, push, or switch branches.
- Talk to the user in Spanish; everything inside the repository is written in English.
- Only open the paths the user points to; do not browse sibling folders.
- Keep `PLAN.md` up to date: when a phase is finished or a decision changes, record what was done, results, and problems solved.

## Code rules

- **Everything in English:** identifiers, comments, file names, and `CMakeLists.txt` comments. The only exception is the Spanish half of the on-screen texts.
- **On-screen text always goes in both languages** and lives in `source/localization/`: `texts.h` has what the app says and `names.cpp` the official names. Never write it in the code that draws it. Use the words of the web app or the official names of the games. The screens ask `ui::Settings` for the language on every frame, so a change is seen at once.
- **Loaders report the reason of a failure** (`api::LoadFailure`), never a sentence: `ui/failure_message` explains it in the language of the user. Only technical details, like the messages of curl, stay in English.
- **Descriptive names.** Single letters and cryptic abbreviations are not allowed as names for variables, parameters, or loop indices (`i`, `j`, `n`, `p`, `res`, `buf`, `err`). Use `pokemonIndex`, `response`, `parseError`, etc.
- **No unnecessary comments.** Code should explain itself through good names and short functions. Only comment the *why* of something non-obvious: library workarounds, hardware or API quirks. No comments that restate the code, and no commented-out code.
- Conventions:
  - `camelCase` for variables and functions.
  - `PascalCase` for types (`struct`, `class`).
  - `kPascalCase` for constants (`kPoochyDexApiUrl`).
  - Lowercase namespaces (`http`).
  - 3-space indentation; function opening brace on its own line.
- No magic numbers: extract them into named constants (`kFrameMilliseconds`).
- Compiled with `-fno-exceptions -fno-rtti`: no exceptions, no `dynamic_cast`/`typeid`.
- Every new `.cpp` file must be added to `target_sources` in `CMakeLists.txt`.

## Platform rules

- **Never block the main loop.** Every network call (`http::Client::get`) runs on a worker thread; the main loop only draws and services `WHBProcIsRunning()` (HOME button).
- Only the main thread may use `gfx::Renderer` and create textures. Skip frames while `isVisible()` is false: SDL discards texture uploads while the HOME menu is open.
- **Each screen has its own `gfx::Renderer` and `gfx::TextureLoader`:** a texture only works in the renderer that created it. On every frame the GamePad ends first, then the TV, and then `gfx::swapScreens()` shows both. SDL must never swap them (`SDL_WINDOW_WIIU_PREVENT_SWAP`).
- **The TV must not slow the GamePad down:** when a frame has no time left, `TvFrames` in `main.cpp` repeats the last picture of the TV. Do not put anything there that has to move smoothly.
- **Touching something is the same as pressing its button:** the screens call `Gamepad::press(Action)` and handle the action in one place. A control written on the screen is drawn with `ui::TouchButtons`, which does it on its own. On the TV it is only a text.
- **A text that names a button is a `ButtonText`:** the Wiimote has other buttons, and `ui::TouchButtons` writes the ones of the last controller used. A new action needs a button in `input/gamepad.cpp` and in both tables of `input/wireless_controllers.cpp`.
- On-screen text is UTF-8 and is drawn with `Renderer::drawText`. The WHB console only shows startup errors, in plain ASCII.
- **There is only one `audio::Speaker`,** and it belongs to `ui::App`: SDL can only open the audio of the Wii U once. It opens when the app starts, or the music of the loading screen would never stop. Its callback runs with a stack of 32 KB and must not wait: it only mixes, and `audio/music_stream` decodes on its own thread.
- HTTPS: root certificates (`data/cacert.pem`, Mozilla bundle) are embedded in the executable. **Do not remove** `CURLOPT_CAPATH = nullptr` in `source/net/http.cpp`: devkitPro's libcurl defaults to a system folder the app cannot read, which fails with `CURLE_SSL_CACERT_BADFILE` (77).
- Compressed responses: only gzip (`CURLOPT_ACCEPT_ENCODING` in `source/net/http.cpp`). **Do not ask for Brotli:** Cemu's recompiler breaks devkitPro's decoder, and correct responses fail now and then with `CURLE_BAD_CONTENT_ENCODING` (61). It stays linked only because libcurl needs it.
- `libcurl.pc` does not declare brotli and `SDL2_ttf.pc` does not declare HarfBuzz: both are linked separately in `CMakeLists.txt`.
- `network::connect()` can block for several seconds: call it only at startup and when the user asks to try again. Everywhere else use `network::waitForConnection()` or `isConnected()`.
- On exit: call `http::requestAbort()` and `join()` worker threads before releasing resources.
- `.clangd` strips GCC-only PowerPC flags so the editor can use `build/compile_commands.json`; it does not affect the build.

## Structure

```
source/
  main.cpp                    startup, main loop, when the TV is drawn, startup errors
  api/poochydex_api.{h,cpp}   PokemonSummary and parsing of the list and of the alternate forms
  api/known_forms.{h,cpp}     what PokéAPI knows about the forms and our own API lacks, and the
                              forms that no filter shows
  api/pokemon_catalog.{h,cpp} loads both lists on a worker thread: SD card first, then the API
  api/pokeapi.{h,cpp}         PokéAPI URLs and parsing of its responses
  api/pokemon_detail.{h,cpp}  PokemonDetail and its format on the SD card
  api/detail_loader.{h,cpp}   loads the details: one thread for the SD card, another for PokéAPI
  api/evolution_family.h      the members of a family and how each one evolves
  api/evolution_loader.{h,cpp} loads the families on a worker thread, only when they are opened
  api/cry.h                   the two kinds of cry
  api/cry_loader.{h,cpp}      loads and decodes one cry at a time on a worker thread
  api/fetch.{h,cpp}           GET that answers a load failure, shared by the loaders
  api/load_failure.h          why something could not be loaded
  api/json.{h,cpp}            helpers over jansson
  audio/sound_decoder.{h,cpp} Ogg Vorbis, MP3, or WAV file -> samples, by its contents
  audio/song.{h,cpp}          decodes a song little by little, in a loop
  audio/music_stream.{h,cpp}  thread that keeps the next seconds of the music ready
  audio/built_in_song.{h,cpp} the song embedded in the executable
  audio/speaker.{h,cpp}       mixes the music and a cry, and plays them with SDL
  audio/pointers.h            unique_ptr for the audio streams of SDL
  cache/sd_cache.{h,cpp}      files under fs:/vol/external01/poochydex/
  gfx/renderer.{h,cpp}        SDL window of a screen, system font, cached text, drawing
  gfx/texture_loader.{h,cpp}  image URL -> texture, with worker threads and SD cache
  gfx/shapes.{h,cpp}          rounded rectangles painted into textures
  gfx/pointers.h              unique_ptr for SDL surfaces and textures
  input/actions.h             the actions, and the tables that turn buttons into them
  input/gamepad.{h,cpp}       joins the actions of all the controllers, with repeat; reads the
                              GamePad and its touch panel
  input/wireless_controllers.{h,cpp} Wiimote, Nunchuk, Classic Controller, and Pro Controller (KPAD)
  input/touch_screen.{h,cpp}  what the finger does as gestures: tap, drag, swipe
  localization/language.h     the languages and the texts that exist in both
  localization/texts.h        everything the app says, in both languages
  localization/names.{h,cpp}  official names of Pokémon, forms, games, types, items, and moves
  net/http.{h,cpp}            curl wrapper: GET into memory, User-Agent, certificates, cancellation
  net/network.{h,cpp}         internet connection (nn::ac)
  platform/worker_thread.{h,cpp} priority of the worker threads
  ui/app.{h,cpp}              has the screens and decides which one is open
  ui/pokemon_pictures.{h,cpp} the pictures of the detail: which ones a Pokémon has, and the next one
  ui/pokemon_filter.{h,cpp}   which generations and forms are marked, and what they accept
  ui/pokemon_selection.{h,cpp} the Pokémon that pass the filter and the selected one, shared by
                              the screens
  ui/settings.{h,cpp}         the choices of the user, saved on the SD card
  ui/list_screen.{h,cpp}      the list; each card is a ui/pokemon_card
  ui/row_scroll.{h,cpp}       position of the list: follows the buttons or the finger
  ui/filter_panel.{h,cpp}     the panel over the list, with a button for each filter
  ui/detail_screen.{h,cpp}    the detail on the GamePad: its controls and what it loads
  ui/detail_view.{h,cpp}      draws the detail on both screens; its parts are ui/detail_card and
                              ui/stats_table
  ui/cry_button.{h,cpp}       the speaker of the card, on the GamePad
  ui/cry_player.{h,cpp}       when each cry plays, which one is next, and its state
  ui/evolution_panel.{h,cpp}  the family, in the place of the panels of the detail
  ui/forms_panel.{h,cpp}      the other forms, in the same place
  ui/games_panel.{h,cpp}      the games of the Pokédex entries, in the same place
  ui/pokedex_entries.{h,cpp}  the entries that a language has, and the one of the chosen game
  ui/evolution_label.{h,cpp}  what a Pokémon needs to evolve, as a text
  ui/tv_screen.{h,cpp}        what the TV shows: follows the list or the detail of the GamePad
  ui/touch_buttons.{h,cpp}    the controls written on the screen, which can be touched
  ui/                         shared parts: bars, Poké Ball card, type badges, spinner, labels,
                              failure message, colors of the forms, theme
assets/icon.png       icon of the Wii U Menu (128x128, without transparency)
assets/splash_*.png   what each screen shows while the app loads (TV 1280x720, GamePad 854x480)
data/cacert.pem       embedded root certificates (refresh from https://curl.se/ca/cacert.pem)
data/music.ogg        embedded song (CC0, from https://opengameart.org/node/94031)
third_party/          audio decoders, without changes. Only `decoders.c` compiles them; the code
                      includes `decoders.h`
LICENSE               MIT License, for the code of this project
THIRD_PARTY_LICENSES.txt licenses of the libraries inside the app: update it when one changes
```

## Data sources

- List: own API `https://poochy-dex-api-node-js.vercel.app/api/pokemon` (1025 Pokémon, `data[]` with `number`, `name`, `type`, `type2`, `generationId`, `sprites`).
- Alternate forms: `https://poochy-dex-api-node-js.vercel.app/api/pokemon-forms`, same shape. Their `generationId` is mostly 0: like in the web app, the one of their species is used. Our own API has priority; the types and pictures it lacks come from `api/known_forms.cpp` and PokéAPI. The forms in no group (`otherForms()`) only appear in the panel of the forms, never in the list.
- Detail: PokéAPI `https://pokeapi.co/api/v2/pokemon/{number}/`, the species URL that it answers, and `/ability/{name}/`. Always by number, also the forms (from 10001 on): some names in our own API do not exist there. Skip the `moves` array when parsing: it is most of the payload. A new game needs its name in `localization/names.cpp`.
- Evolutions: `evolution_chain.url` of `https://pokeapi.co/api/v2/pokemon-species/{number}/`. Only the ways marked as `is_default` are shown. A new item or move needs its name in `localization/names.cpp`.
- Cries: `https://raw.githubusercontent.com/PokeAPI/cries/main/cries/pokemon/{latest,legacy}/{number}.ogg`. Do not trust the `.ogg`: some are MP3 or WAV.
- Sprites: PNG/JPEG on `i.imgur.com` (128×128 icon, 512×512 Home model). Requires a `User-Agent`. `sugimoriArt` (JPEG, white background) and `globalLinkArt` (PNG) have up to 1000 pixels and only exist for some Pokémon: `gfx/texture_loader` reduces them to 512. The own API has no shiny models from #494 on: those come from the PokéAPI sprites repository.

## Plan

Summary only; details in [PLAN.md](PLAN.md).

- [x] **Phase 0**: HTTPS + JSON in a console against all three hosts.
- [x] **Phase 1**: SDL2 list (grid, icons loaded in the background, cache in `fs:/vol/external01/poochydex/`). Checked in Cemu and on a real Wii U.
- [x] **Phase 2**: detail screen (Home model, shiny, types, abilities, stats, Pokédex entry). Checked in Cemu and on a real Wii U.
- [x] **Phase 3**: filters, es/en language toggle, touchscreen, dual screen, evolution chain, Wiimote / Classic / Pro Controller. Checked in Cemu and on a real Wii U, except the wireless controllers, not confirmed there yet.
- [x] **Version 0.1.0**: published on 2026-12-22. The rest of the pending work is in section 9 of PLAN.md.
- [ ] **PS Vita port**: started on 2026-12-22 in its own repository, `poochydex-vita`, which has its own plan.
- Out of scope for now: moves, locations, camera, login, hunts, music, profile.
