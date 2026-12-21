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

## 6. Phase 1: list screen (next)

**Goal:** browse all 1025 Pokémon in a grid with icons, using the GamePad.

Planned structure:
```
source/
  main.cpp                 SDL init, main loop, screen switching
  api/poochydex_api.{h,cpp} fetch + parse /api/pokemon into std::vector<PokemonSummary>
  cache/sd_cache.{h,cpp}   read/write files under fs:/vol/external01/poochydex/
  gfx/renderer.{h,cpp}     SDL window/renderer, system font, text and texture helpers
  gfx/texture_loader.{h,cpp} PNG bytes -> SDL_Texture (SDL2_image), background download queue
  ui/list_screen.{h,cpp}   grid layout, selection, scrolling
```

Steps:
1. Replace the WHB console with SDL2 (window, renderer, system font). Show a "Loading..." screen.
2. Fetch the list on a worker thread; parse into a `PokemonSummary` struct (`number`, `name`, `type`, `type2`, `generationId`, `iconUrl`, `homeUrl`, `homeShinyUrl`).
3. Cache the raw list JSON on the SD card; on startup load from cache first, then refresh in the background.
4. Draw the grid: number, name, and type badges (colored rectangles with the type name as text, no image assets).
5. Input: D-pad / left stick to move the selection, L / R to jump a page, auto-scroll to keep the selection visible.
6. Icons: download only for visible cells on a worker thread, decode on the main thread (SDL textures must be created on the render thread), cache PNGs on the SD card, keep a bounded in-memory texture cache.

Done when: the list opens in under a few seconds from cache, scrolls smoothly at 60 fps, and icons fill in without freezing the UI.

## 7. Phase 2: detail screen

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
- Networking behavior in Cemu vs. real hardware (Phase 0 was confirmed on real hardware).
