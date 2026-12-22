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

- **Everything in English:** identifiers, comments, on-screen text, error messages, and `CMakeLists.txt` comments.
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
- On-screen text is UTF-8 and is drawn with `Renderer::drawText`. The WHB console only shows startup errors, in plain ASCII.
- HTTPS: root certificates (`data/cacert.pem`, Mozilla bundle) are embedded in the executable. **Do not remove** `CURLOPT_CAPATH = nullptr` in `source/net/http.cpp`: devkitPro's libcurl defaults to a system folder the app cannot read, which fails with `CURLE_SSL_CACERT_BADFILE` (77).
- `libcurl.pc` does not declare brotli and `SDL2_ttf.pc` does not declare HarfBuzz: both are linked separately in `CMakeLists.txt`.
- `network::connect()` can block for several seconds: call it only at startup and when the user asks to try again. Everywhere else use `network::waitForConnection()` or `isConnected()`.
- On exit: call `http::requestAbort()` and `join()` worker threads before releasing resources.
- `.clangd` strips GCC-only PowerPC flags so the editor can use `build/compile_commands.json`; it does not affect the build.

## Structure

```
source/
  main.cpp                    startup, main loop, startup errors
  api/poochydex_api.{h,cpp}   PokemonSummary and parsing of the list
  api/pokemon_catalog.{h,cpp} loads the list on a worker thread: SD card first, then the API
  api/pokeapi.{h,cpp}         PokéAPI URLs and parsing of its responses
  api/pokemon_detail.{h,cpp}  PokemonDetail and its format on the SD card
  api/detail_loader.{h,cpp}   loads the details: one thread for the SD card, another for PokéAPI
  api/json.{h,cpp}            helpers over jansson
  cache/sd_cache.{h,cpp}      files under fs:/vol/external01/poochydex/
  gfx/renderer.{h,cpp}        SDL window, system font, cached text, drawing
  gfx/texture_loader.{h,cpp}  image URL -> texture, with worker threads and SD cache
  gfx/shapes.{h,cpp}          rounded rectangles painted into textures
  gfx/pointers.h              unique_ptr for SDL surfaces and textures
  input/gamepad.{h,cpp}       GamePad buttons as actions, with repeat
  net/http.{h,cpp}            curl wrapper: GET into memory, User-Agent, certificates, cancellation
  net/network.{h,cpp}         internet connection (nn::ac)
  platform/worker_thread.{h,cpp} priority of the worker threads
  ui/app.{h,cpp}              has the screens and decides which one is open
  ui/pokemon_selection.{h,cpp} the list and the selected Pokémon, shared by the screens
  ui/list_screen.{h,cpp}      the list; each card is a ui/pokemon_card
  ui/detail_screen.{h,cpp}    the detail; its parts are ui/detail_card and ui/stats_table
  ui/                         shared parts: bars, Poké Ball card, type badges, spinner, labels, theme
data/cacert.pem       embedded root certificates (refresh from https://curl.se/ca/cacert.pem)
```

## Data sources

- List: own API `https://poochy-dex-api-node-js.vercel.app/api/pokemon` (1025 Pokémon, `data[]` with `number`, `name`, `type`, `type2`, `generationId`, `sprites`).
- Detail: PokéAPI `https://pokeapi.co/api/v2/pokemon/{number}/`, `/pokemon-species/{number}/`, and `/ability/{name}/`. Always by number: some names in our own API do not exist there. Skip the `moves` array when parsing: it is most of the payload.
- Sprites: PNG/JPEG on `i.imgur.com` (128×128 icon, 512×512 Home model). Requires a `User-Agent`. The own API has no shiny models from #494 on: those come from the PokéAPI sprites repository.

## Plan

Summary only; details in [PLAN.md](PLAN.md).

- [x] **Phase 0**: HTTPS + JSON in a console against all three hosts.
- [x] **Phase 1**: SDL2 list (grid, icons loaded in the background, cache in `fs:/vol/external01/poochydex/`). Checked in Cemu; real hardware pending.
- [x] **Phase 2**: detail screen (Home model, shiny, types, abilities, stats, Pokédex entry). Checked in Cemu; real hardware pending.
- [ ] **Phase 3**: filters, es/en language toggle, touchscreen, dual screen, evolution chain.
- Out of scope for now: moves, locations, cries, camera, login, hunts, music, profile.
