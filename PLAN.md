# Poochydex U: Project Plan and Context

This file preserves the full context of the project: where it comes from, what was decided and why, what has been done, and what comes next. Read it before starting any new phase. `CLAUDE.md` holds the working rules; this file holds the history and the roadmap.

## 1. Origin

Poochydex U is a native Wii U port of **Poochydex**, the author's own Pokédex web app.

**Original app (Angular):**
- Angular 22 + Angular Material + Tailwind, also shipped to Android with Capacitor.
- Modules: `pokedex` (list, detail, abilities, regional Pokédex, hunts, camera scan), `auth`, `profile`, `movements`, `poochyDexApi` (CRUD for the author's own API), plus shared services (cache, language, music, theme, etc.).
- Only the **Pokédex list and detail screens** are being ported. Everything else is out of scope (see section 4).

### Why a native port and not the Wii U browser

The Wii U Internet Browser is a 2012-era WebKit with roughly ES5-level JavaScript. Modern Angular does not support ES5 browsers, so the existing app cannot run there. A native app built with devkitPPC + wut was chosen instead: the Angular code is not reused, only its logic, data sources, and screen design.

## 2. How the Angular Pokédex works (reference for the port)

### List screen (`ListPokemonComponent`, route `pokedex/list`)
- Data: **one request** to the author's API: `GET https://poochy-dex-api-node-js.vercel.app/api/pokemon`
  - Response: `{ success, message, data: Pokemon[] }`. 1025 entries, ~345 KB.
  - `Pokemon`: `id`, `number`, `name`, `type`, `type2?`, `generationId`, `sprites { homeUrl, homeShinyUrl, iconUrl, sugimoriArt?, globalLinkArt? }`.
- Alternate forms: `GET /api/pokemon-forms` (same shape). Used only by the filter.
- Shows a grid of cards with progressive loading (60 at a time on scroll).
- Card content: `N° #001`, icon sprite, display name, type 1 and type 2 icons.
- Filters: generations 1–9 (multi-select) and form groups `alola`, `galar`, `paldea`, `hisui`, `gmax`, `mega` (matched by name suffix, e.g. `-alola`). Forms are included only if their base Pokémon (same `number`) is in a selected generation. The result is de-duplicated by `number-name` and sorted by `number`.

### Detail screen (`ShowPokemonComponent`, route `pokedex/show-pokemon/:name`)
Requests, in order:
1. `GET https://pokeapi.co/api/v2/pokemon/{name}/` (~320 KB, mostly the `moves` array). Fields used: `id`, `name`, `types`, `stats`, `abilities`, `height` (decimeters), `weight` (hectograms), `species`, `sprites`, `cries`.
2. `GET https://pokeapi.co/api/v2/pokemon-species/{species.name}/` (~77 KB). Fields used: `names` (Japanese names), `genera`, `flavor_text_entries`, `pokedex_numbers`, `evolution_chain.url`, `varieties`, `color`, `egg_groups`.
3. One `GET /ability/{name}/` **per ability** to obtain localized ability names (`names[].language.name` / `names[].name`).
4. One `GET` **per move** for move details (this is the part that was dropped, see section 4).

Sections on the page: info (name, Japanese name, sprite selector Home / Home Shiny / Sugimori / Global Link, types, abilities, egg groups), previous/next navigation, Pokédex entries (flavor text filtered by language, per game version), regional Pokédex numbers, stats, evolution chain, varieties, locations, moves, cry, sprite gallery.

Stats: labels `PS, Ataque, Defensa, At. esp, Def. esp, Velocidad` (es) / `HP, Attack, Defense, Sp. Atk, Sp. Def, Speed` (en). Bar width is relative to the Pokémon's own highest stat; the total is the sum of all six.

Language: the app supports `es` and `en`; Spanish is the author's primary language.

### Sprites
All sprites are hosted on `i.imgur.com`: icons are 128×128 PNG (~12 KB), Home models are 512×512 PNG (~116 KB), Sugimori art is JPEG. imgur may reject clients without a `User-Agent` and can rate-limit, so caching matters.

## 3. Technical stack (decided)

| Need | Choice | Package |
|------|--------|---------|
| Language | C++17, no exceptions, no RTTI | devkitPPC |
| Platform | wut, packaged as `.wuhb` (Aroma / Cemu) | `wiiu-dev` |
| HTTPS | libcurl + mbedTLS, Mozilla CA bundle embedded in the binary | `wiiu-curl`, `wiiu-mbedtls` |
| JSON | jansson | `ppc-jansson` |
| Graphics | SDL2 + SDL2_image (PNG/JPEG) | `wiiu-sdl2`, `wiiu-sdl2_image` |
| Text | SDL2_ttf with the Wii U system font (`OSGetSharedData(OS_SHAREDDATATYPE_FONT_STANDARD, ...)` in `coreinit/memory.h`) so no font file has to be bundled | `wiiu-sdl2_ttf` |
| Input | VPAD (GamePad); KPAD (Wiimote / Pro Controller) later | wut |
| Cache | Files on the SD card under `fs:/vol/external01/poochydex/` | wut devoptab |

## 4. Scope decisions

**In scope:** list, detail (core sections), filters, es/en, touchscreen, evolution chain.

**Out of scope for now:**
- **Moves.** The Angular app fires one request per move (often 100+) with `forkJoin`; on the Wii U that would take minutes. It is also the largest and most complex UI (500 lines of TS, 314 of HTML). If it comes back later, two options:
  1. Lightweight: show only move name + learn level, which are already in `/pokemon/{name}` (no extra requests).
  2. Full: add an endpoint to the Poochydex API that returns moves already resolved (localized name, type, level) in one call; this would also speed up the Angular app.
- Locations, cries, camera scan, login/auth, hunts, music, profile, CRUD screens, sprite gallery.

## 5. Phase 0: done

Goal: prove HTTPS + JSON work on real hardware before writing any UI.

Implemented: `source/net/http.{h,cpp}` (curl wrapper with embedded certificates, `User-Agent`, timeouts, gzip/brotli, abort flag) and `source/main.cpp` (console test running on a worker thread).

Results on real hardware (2026-12-21):

| Host | Status | Size | Time |
|------|--------|------|------|
| Poochydex API (`/api/pokemon`) | 200 | 345,584 bytes | 3197 ms (likely Vercel cold start) |
| PokéAPI (`/pokemon-species/1/`) | 200 | 77,336 bytes | 393 ms |
| imgur (128×128 icon) | 200 | 12,256 bytes | 681 ms |

Problems found and solved:
- **`CURLE_SSL_CACERT_BADFILE` (77):** devkitPro's libcurl has a compiled-in default CA path (`/vol/storage_mlc01/sys/title/0005001b/10054000/content/scerts`) that the app cannot read. Fixed by setting `CURLOPT_CAPATH` and `CURLOPT_CAINFO` to `nullptr` and using only `CURLOPT_CAINFO_BLOB`.
- **Brotli link errors:** `libcurl.pc` does not declare brotli; linked explicitly via `libbrotlidec`.
- **`ACConnect()` returns `NNResult`, not `bool`:** use `NNResult_IsFailure`.
- **WHB console font has no UTF-8:** on-screen text must be ASCII until SDL2_ttf is in place.
- **Editor errors:** clangd needs `.clangd` (strips GCC-only flags, adds devkitPPC C++ headers) plus `build/compile_commands.json`.

## 6. Phase 1: list screen (done in Cemu, pending real hardware)

Goal: browse all 1025 Pokémon in a grid with icons, using the GamePad.

What it does:
- Grid of 7 × 3 cards (number, icon, name, type badges) based on the web design: Poké Ball card, dark theme, and type colors taken from the web icons. No image assets are bundled.
- D-pad / left stick move the selection and L / R jump one page; both repeat while held. The header shows the position and the loading state, and the footer the full name of the selected Pokémon.
- The list is read from the SD card first and refreshed from the API in the background. If the refresh fails, the saved list stays on screen and X tries again.
- Four worker threads load the icons on screen plus one row above and below. Icons that scroll away leave the queue, and failed downloads are retried after 1 s, 2 s, 4 s... up to 64 s.

Changes from the original plan:
- **Images are decoded on the worker threads**, not on the main thread, which only uploads the pixels (up to 4 images per frame).
- **`http::Client` replaces `http::get`.** It keeps the connection open between requests: measured from a Mac, the first icon takes about 710 ms and the next ones 270 ms. Each worker thread has its own.
- Icons are saved in `images/` under their imgur file name, so a sprite with a new URL is downloaded again.

Results in Cemu 2.6 on macOS (2026-12-21), using a test build with scripted GamePad input:

| Check | Result |
|-------|--------|
| List visible, from the SD card | 0.4 s after SDL starts |
| List visible, first launch | 0.9 to 2.5 s, depending on the network |
| Scrolling and jumping pages | 60 fps, with isolated frames of up to 26 ms |
| Icons downloaded on first launch | 28 (21 visible + the next row) |
| Exit during downloads | 145 ms, no partial files |

Checked on a desktop build of the same sources: no internet with and without a saved list, recovery with X, damaged cache files, no SD card, going through the HOME menu, and a missing system font.

Problems found and solved:
- **HarfBuzz link errors:** `SDL2_ttf.pc` does not declare it; linked explicitly.
- **SDL and ProcUI:** `WHBProcInit()` must run before `SDL_Init()`; otherwise SDL takes control of ProcUI and `WHBProcIsRunning()` cannot be used.
- **HOME menu:** SDL silently discards texture uploads while it is open, so the main loop skips frames until `Renderer::isVisible()` is true again.
- **Draw calls are expensive:** SDL allocates a GPU buffer for each one. Shapes are painted once into textures and texts are cached as textures (130 to 190 calls per frame).
- **New texts are the slowest part of a frame:** about 4 ms per frame are spent on them and the rest wait for the next frames. The header and the footer are drawn before the grid so that they never have to wait. With texts made ten times slower, Cemu still ran at 60 fps.
- **CMake fails after moving the project folder**, because `build/CMakeCache.txt` keeps the old path. Configure again with `cmake --fresh` and the toolchain file.
- **macOS slows Cemu down when its window is not in front** (after about 30 s): measure performance with the window in front.
- **`SDL_RenderReadPixels` is broken in the Wii U port** (it does not wait for the GPU and miscalculates the rows). The app does not use it; do not rely on it for screenshots.

Still to check on real hardware:
- Frame rate while scrolling: the console is slower than Cemu on a modern computer.
- Type names inside their badges: the console font may be wider than the one in Cemu.
- HOME menu: opening it, returning, and exiting. Exiting while the console is still connecting to the network may take a few seconds, because `ACConnect()` cannot be cancelled.

## 7. Phase 2: detail screen (next)

- A opens the selected Pokémon, B goes back.
- Requests: `/pokemon/{name}` (skip `moves` while parsing), `/pokemon-species/{name}`, and `/ability/{name}` per ability. Cache only the fields used.
- Show: Home sprite (512×512, scaled), types, abilities (localized, hidden ability marked), height (m) and weight (kg), six stats as bars + total, genus and one Pokédex entry in the current language.
- X toggles normal / shiny (when `homeShinyUrl` exists). ZL / ZR go to the previous / next Pokémon by number.

## 8. Phase 3: extras

- Generation and form filters (same rules as the Angular filter, section 2).
- es / en language toggle (stat labels, type names, flavor text, ability names).
- Touchscreen on the GamePad.
- Dual screen: list on the GamePad, detail on the TV.
- Evolution chain (`evolution_chain.url` from the species).
- Wiimote / Pro Controller support.

## 9. Open questions

- License for the repository (not chosen yet).
- Default UI language: probably Spanish, with English as an option.
- Whether to move the heavy PokéAPI aggregation (moves, abilities) into the Poochydex API to reduce requests from the console.
