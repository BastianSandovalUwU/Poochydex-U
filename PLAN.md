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
| Sound | SDL2, with stb_vorbis and dr_mp3 inside the repository | `wiiu-sdl2` |
| Input | VPAD (GamePad); KPAD (Wiimote, Classic Controller, and Pro Controller) | wut |
| Cache | Files on the SD card under `fs:/vol/external01/poochydex/` | wut devoptab |

## 4. Scope decisions

**In scope:** list, detail (core sections), filters, es/en, touchscreen, evolution chain.

**Out of scope for now:**
- **Moves.** The Angular app fires one request per move (often 100+) with `forkJoin`; on the Wii U that would take minutes. It is also the largest and most complex UI (500 lines of TS, 314 of HTML). If it comes back later, two options:
  1. Lightweight: show only move name + learn level, which are already in `/pokemon/{name}` (no extra requests).
  2. Full: add an endpoint to the Poochydex API that returns moves already resolved (localized name, type, level) in one call; this would also speed up the Angular app.
- Locations, camera scan, login/auth, hunts, music, profile, CRUD screens, sprite gallery.

## 5. Phase 0: done

Goal: prove HTTPS + JSON work on real hardware before writing any UI.

Implemented: `source/net/http.{h,cpp}` (curl wrapper with embedded certificates, `User-Agent`, timeouts, gzip, abort flag) and `source/main.cpp` (console test running on a worker thread).

Results on real hardware (2026-12-21):

| Host | Status | Size | Time |
|------|--------|------|------|
| Poochydex API (`/api/pokemon`) | 200 | 345,584 bytes | 3197 ms (likely Vercel cold start) |
| PokéAPI (`/pokemon-species/1/`) | 200 | 77,336 bytes | 393 ms |
| imgur (128×128 icon) | 200 | 12,256 bytes | 681 ms |

Problems found and solved:
- **`CURLE_SSL_CACERT_BADFILE` (77):** devkitPro's libcurl has a compiled-in default CA path (`/vol/storage_mlc01/sys/title/0005001b/10054000/content/scerts`) that the app cannot read. Fixed by setting `CURLOPT_CAPATH` and `CURLOPT_CAINFO` to `nullptr` and using only `CURLOPT_CAINFO_BLOB`.
- **Brotli link errors:** `libcurl.pc` does not declare brotli; linked explicitly via `libbrotlidec`.
- **Downloads that failed now and then with `CURLE_BAD_CONTENT_ENCODING` (61)**, found during Phase 3: the responses were correct, but Cemu's recompiler breaks devkitPro's Brotli decoder, which then rejects them depending on how many bytes arrive in the first piece. The same program works with Cemu's `--force-interpreter`, so a real console should not be affected (not tested). Fixed by asking only for gzip, which works in every case tried and takes practically the same (+0.7 % in 76 PokéAPI responses). In Cemu, opening the details of the last 22 Pokémon with an empty SD card went from 2 loaded to all 22, and 1064 more requests had no failures. Brotli is still linked because libcurl needs it.
- **`ACConnect()` returns `NNResult`, not `bool`:** use `NNResult_IsFailure`.
- **WHB console font has no UTF-8:** on-screen text must be ASCII until SDL2_ttf is in place.
- **Editor errors:** clangd needs `.clangd` (strips GCC-only flags, adds devkitPPC C++ headers) plus `build/compile_commands.json`.

## 6. Phase 1: list screen (done)

Goal: browse all 1025 Pokémon in a grid with icons, using the GamePad.

What it does:
- Grid of 7 × 3 cards (number, icon, name, type badges) based on the web design: Poké Ball card, dark theme, and type colors taken from the web icons. No image assets are bundled.
- D-pad / left stick move the selection and L / R jump one page; both repeat while held. The header shows the position and the loading state, and the footer the full name of the selected Pokémon.
- The list is read from the SD card first and refreshed from the API in the background. If the refresh fails, the saved list stays on screen and Y tries again (it was X until Phase 2).
- Four worker threads load the icons on screen plus one row above and below. Icons that scroll away leave the queue, and failed downloads are retried after 1 s, 2 s, 4 s... up to 64 s.

Changes from the original plan:
- **Images are decoded on the worker threads**, not on the main thread, which only uploads the pixels (up to 4 icons per frame).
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

## 7. Phase 2: detail screen (done)

Goal: see everything about one Pokémon, one button away from the list.

What it does:
- A opens the selected Pokémon and B goes back to the list, with the last viewed one selected. ZL / ZR go to the previous / next one and repeat while held. X changes the picture (only normal / shiny until version 0.1.0; see "Pictures of the detail" in section 8). Y tries again after an error, also in the list.
- Left: a big version of the Poké Ball card with the Home model, types, height, and weight. Right: the six stats with the colors and bar widths of the web app, their total, the abilities (hidden one marked), and the most recent Pokédex entry with its game.
- Name and types appear at once, because the list already has them. The first time, the rest takes 3 to 5 requests: `/pokemon/{number}/`, `/pokemon-species/{number}/`, and `/ability/{name}/` for each ability not saved yet. The next and previous Pokémon are loaded in advance, with their models.
- Only the fields used are saved, in English and Spanish: `pokemon/0006.json` (about 800 bytes) and `abilities/blaze.json`. Saved Pokémon open without internet.
- The list icon takes the place of the model while it loads, or when it is not available offline.
- On-screen text stays in English until the language toggle of Phase 3. Egg groups, gender, generation, and regional numbers were left out.

Changes from the original plan:
- **Pokémon are requested by number, not by name.** `frillish`, `jellicent`, and `pyroar` do not exist in PokéAPI (they are `frillish-male` and so on) and return 404. The web app requests them by name, so they probably fail there too (seen in its code, not tested).
- **Shiny models from PokéAPI.** The Poochydex API only has `homeShinyUrl` for #1 to #493. The other 532 come from the PokéAPI sprites repository, in the same style; all of them were found in its file index.
- **Two threads load the details:** one reads the SD card and the other downloads, so a slow connection never delays what is already saved.
- **Connecting is only tried at startup and when pressing Y**, because `ACConnect()` can block for several seconds. Everything else uses `network::waitForConnection()`, which only waits for the attempt in progress.
- **A download stops between requests when another Pokémon becomes more urgent.** After holding ZR for 20 steps, the last Pokémon is ready in 0.6 to 0.9 s; before, it took more than 1.8 s.
- **Textures are uploaded by size:** up to 256 KB per frame, which is four icons or one model (1 MB each).

Results in Cemu 2.6 on macOS (2026-12-21), using a test build with scripted GamePad input:

| Check | Result |
|-------|--------|
| Opening, changing Pokémon, and holding ZR | 60 fps, slowest frame 19 ms |
| List visible, from the SD card | 0.37 s after SDL starts (0.35 s before this phase) |
| Exit while downloading details | 0.2 s, no partial files |

Results on a desktop build of the same sources:

| Check | Result |
|-------|--------|
| Details from PokéAPI | 0.3 to 1.3 s for most Pokémon |
| Details from the disk | 3 ms |
| 46 Pokémon compared with the PokéAPI tables | No differences |

Also checked on the desktop build: no internet with and without saved data, a connection attempt that takes 5 s, damaged files, no SD card, a Pokémon that does not exist, a text twice as long as the longest one, a wider font, going through the HOME menu, and tools that detect undefined behavior and invalid memory accesses.

Problems found and solved:
- **Painting the big card and the panels delayed the list by 0.4 s.** Shapes now only visit the pixels they cover and skip the square root outside the corners. The result is identical pixel by pixel.
- **Stretching a bar deforms its round ends:** each bar is drawn in two clipped halves of a full one.
- **Some Pokédex entries have line breaks** meant for the screen of their game. They are replaced with spaces.
- **Images could take up to 64 s to come back** after recovering the connection, because the wait between attempts also grew while offline. Now it only grows when there is a connection.

Still to check on real hardware:
- How long the first opening takes, and whether uploading a model costs a frame.
- How long `ACConnect()` blocks without a network.
- The layout with the console font. A paragraph that does not fit uses a smaller size.

## 8. Phase 3: extras (done)

- [x] es / en language toggle. Checked in Cemu and on a real Wii U.
- [x] Generation and form filters (same rules as the Angular filter, section 2). Checked in Cemu and on a real Wii U.
- [x] Touchscreen on the GamePad. Checked in Cemu and on a real Wii U.
- [x] Dual screen: list on the GamePad, detail on the TV. Checked in Cemu and on a real Wii U.
- [x] Evolution chain (`evolution_chain.url` from the species). Checked in Cemu and on a real Wii U.
- [x] Wiimote, Classic Controller, and Pro Controller support. Checked in Cemu with simulated buttons; not confirmed on a real Wii U yet.

### Language toggle

Goal: use the whole app in Spanish or in English.

What it does:
- The + button changes the language in both screens, at once and without downloading anything: the details were already saved in both languages. The footer names the language it changes to.
- Everything on the screen changes: titles, controls, notices, errors, stats, types, abilities, category, Pokédex entry, and its game. The words are the ones of the web app, and the names are the official ones, taken from the PokéAPI tables.
- The list now shows the official names too. 21 Pokémon have another name in Spanish (Great Tusk is Colmilargo), and 52 identifiers of the Poochydex API do not give the official name, because they include a form or lack punctuation ("Tornadus Incarnate", "Nidoran F").
- The choice is saved in `settings.json`, on the SD card.

Decisions:
- **It starts in Spanish**, like the web app, whatever the language of the console is.
- **All the texts are together** in `source/localization/`, each one in both languages. The code that draws them only knows their name.
- **Loaders report the reason of a failure instead of a sentence** (`api::LoadFailure`), so that it can be explained in both languages, even if the language changes afterwards. Below, in small letters, are the HTTP status or the message of curl, which only exists in English.
- **A text that PokéAPI has not translated yet is shown in English**, which can happen with new Pokémon.
- The errors that prevent the app from starting stay in English: they are drawn by the system console, before any setting is read.

Checks (2026-12-21):

| Check | Result |
|-------|--------|
| The names of the 1025 Pokémon, 18 types, and 7 games, compared with the PokéAPI tables | No differences |
| Width of every name and text in both languages, with the font of Cemu | All fit, none is shortened |
| Changing the language in Cemu 2.6 | 60 fps; the 15 to 19 new texts take about 3 ms, in a single frame |

Also checked on a desktop build of the same sources: remembering the choice, changing it right before exiting, damaged or unreadable settings, no SD card, and every kind of failure (no connection, HTTP error, closed connection, unexpected response) in both languages.

Problems found and solved:
- **"Fantasma" and "Velocidad" barely fit:** the badges of the list are now 74 pixels wide instead of 72, and the names of the stats have 110 instead of 100.

When the Poochydex API adds Pokémon, `localization/names.cpp` needs the ones whose official name cannot be deduced from their identifier, or is different in Spanish.

Still to check on real hardware:
- That the console font has ♀ and ♂ (Nidoran), and that "Fantasma" fits in its badge.

### Generation and form filters

Goal: reduce the list to some generations, and add the alternate forms to it.

What it does:
- X opens a panel over the list with the nine generations and the six groups of forms, with the texts and colors of the web app. Each change is seen at once in the list behind the panel, and in the number of Pokémon.
- The rules are the ones of section 2: the forms are added to the normal Pokémon, never replace them, and only appear when their generation is included.
- The cards of the forms have a label with their group. Their full official name ("Raichu de Alola", "Mega-Charizard X") is in the footer and in the detail screen, where they have their own types, stats, abilities, and shiny model.
- The header of the list says which filters are marked.

Decisions:
- **Nothing is marked at the start, which means all the generations, and there is no "apply" button.** These are the two differences from the web app: with a controller, they save steps.
- **The filters are forgotten when the app closes**, so it always starts with the whole list.
- **When a filter hides the selected Pokémon, the closest one is selected.** Removing the filter goes back to the first one, unless the user has moved in between.
- **The Poochydex API has priority over PokéAPI.** What it lacks about the 161 forms (the types of 85, the icons of 26, the models of 41, and all the shiny models) comes from `api/known_forms.cpp`, a table made from the PokéAPI files, and from the PokéAPI sprites repository.
- **The category and the Pokédex entry of a form are the ones of its species**, like in the web app: PokéAPI does not have them for each form.
- **The Gigantamax forms weigh "????.? kg"**, like in the games. The 1000 kg of PokéAPI are only a filler.
- **Five forms of the API are never shown**, like in the web app, because they belong to no group: Primal Kyogre and Groudon, Origin Dialga and Palkia, and White-Striped Basculin.

Checks (2026-12-22):

| Check | Result |
|-------|--------|
| The 32,768 combinations of filters, compared with the method of the web app | The same Pokémon in all of them |
| Details of the 161 forms, compared with the PokéAPI tables | No differences |
| English names of the 161 forms, compared with the PokéAPI tables | No differences. The Spanish ones follow the pattern of the games: PokéAPI does not have them |
| Icon, model, and shiny model of the 161 forms | All of them can be downloaded |
| Width of every name in both languages, with the font of Cemu | All fit, none is shortened |
| Panel, marking filters, and moving through the list with all the forms, in Cemu 2.6 | 60 fps |
| List visible, from the SD card | 0.35 s after SDL starts (0.38 s before the filters) |

Also checked on a desktop build of the same sources: forms that fail to load (HTTP error, closed connection, unexpected or empty response) and trying again with Y, a damaged copy of the forms, no connection, exiting during the download, and a new list that leaves the filter without matches while the detail screen is open.

Problems found and solved:
- **The panel delayed the start by about 60 ms**, because the background of every card and panel was painted pixel by pixel. Now their inside is filled at once (`gfx/shapes.cpp`), with the same result.
- **The labels were hard to see**, because the color of three groups is close to the red of the card: they have a white outline.
- **Some addresses of the API do not lead to a picture.** 83 of them go through `imgur.com`, which redirects and takes twice as long, and are changed to `i.imgur.com`. Another 4 are incomplete, and count as missing.

Mistakes in the data of the Poochydex API. The app shows them, because the API has priority:
- Types: Mega Barbaracle should be Rock/Fighting (it is Rock/Water), Mega Dragalge should be Poison/Dragon (it is Water/Poison), and Mega Drampa should be Normal/Dragon (it is Dragon/Normal). Primal Groudon should be Ground/Fire (it is Ground), but no filter shows it.
- `avallug-hisui` should be `avalugg-hisui`. The app accepts both.
- Missing forms: Galarian Darumaka, Darmanitan, Yamask, and Stunfisk, and 23 recent Mega Evolutions.

When the Poochydex API adds forms, they appear on their own. Two tables may need them:
- `api/known_forms.cpp`, if they are newer than the table. It already has the missing ones above.
- `localization/names.cpp`, if a species has several forms of the same group (Darmanitan, Tatsugiri).

Still to check on real hardware:
- That the panel and the list with all the forms keep the 60 fps.

### Touchscreen

Goal: use the whole app with the finger or the stylus, without losing anything of the buttons.

What it does:
- **List:** tapping a card opens it, like in the web app. Dragging moves the list, which goes on after a quick movement and always stops at a whole row. A tap stops it. The bar on the right goes through the whole list.
- **Filters:** tapping a filter marks or unmarks it, and tapping outside the panel closes it.
- **Detail:** swiping changes the Pokémon, and tapping the picture changes between normal and shiny.
- The controls that can be touched look like buttons, also the ones to try again after a failure.

Decisions:
- **Touching something presses its button** (`Gamepad::press`), so each action is written only once.
- **Each touch belongs to the place where it began.** It is a tap until it moves 20 px (2 mm on the GamePad).
- **With the buttons, the list follows the selection; with the finger, the selection follows the list.** It keeps its column and stays on the visible rows, so the D-pad goes on from there.
- **The scroll bar only moves when the touch begins on its thumb**, to avoid jumping by accident.
- **A touch is ignored until the finger lifts** when the HOME menu opens in the middle of it, or when it began on another screen.
- **The panel is read with VPAD** (`tpNormal` and its calibration), because SDL only does it for an open joystick. Samples marked as not valid, common when the finger arrives or leaves, keep the previous position.

Checks (2026-12-22):

| Check | Result |
|-------|--------|
| Moving through the list with the buttons, compared with the previous version | Same selection and scroll in 89,934 frames |
| 3,579 simulated taps on the cards and the gaps between them | Each one opens the card under it |
| Drags, quick movements, and scroll bar, in lists of 22 to 1191 Pokémon | The cards do not slip from the finger, and the list always stops at a whole row |
| Five random sessions with touches, buttons, and the HOME menu, looking for memory errors and undefined behavior | None |
| Every gesture and most of the buttons, in Cemu 2.6, in both languages | Correct, with the calibration of the emulator |
| Quick movements through the 1191 cards, in Cemu 2.6 | 60 fps |
| List visible, from the SD card | 0.35 s after SDL starts (0.33 s before): one more frame, because the footer has more texts |

The touches were simulated: nobody has used a mouse or a real panel yet.

Still to check on real hardware:
- The precision of the panel, above all when the finger lifts after a quick movement.
- That the buttons at the bottom are comfortable: they are about 5 mm high, fine for the stylus and tight for a finger. That is why the most common actions also have a gesture.
- That the list keeps the 60 fps while it moves.

### Dual screen

Goal: use the TV to show more, instead of repeating the picture of the GamePad.

What it does:
- **In the list and in the filters**, the TV shows the detail of the selected Pokémon. It changes when the selection has been still for a quarter of a second, so going through the list does not make the TV flicker or download every detail on the way.
- **With a detail open**, the TV shows the same one at once, also when it is shiny. Its footer only has the − button, because nothing can be touched there.
- **The − button** changes between this and the same picture on both screens. The choice is saved in `settings.json`, next to the language.
- The TV repeats the GamePad while it has nothing to show: until the list loads, or when it fails.

Decisions:
- **It starts with a different picture on each screen.**
- **Each screen has its own SDL window, with its own fonts and images**, because a texture only works in the renderer that created it.
- **The app swaps the screens, not SDL** (`SDL_WINDOW_WIIU_PREVENT_SWAP`), which would do it once for each window. The window of the GamePad also goes to the TV, and the one of the TV replaces it when it ends later. `gfx::swapScreens()` shows both at the same time.
- **The TV gives way to the GamePad.** Its picture is almost always still, so it is repeated when the GamePad needed more than 8 ms of the frame, up to 30 frames in a row.
- **The TV loads up to two images at the same time**, and the GamePad four: the TV only needs an icon and the model that replaces it.
- **The same image is never loaded twice at the same time** (`ImageTurn` in `gfx/texture_loader.cpp`): one screen could read a file that the other one is still writing.
- **"D-Pad: Move" is no longer in the footer of the list**, to make room for the new button.
- **`ui/detail_view` draws the detail for both screens.** `ui/detail_screen` only has its controls, and `ui/tv_screen` decides what the TV shows.

Checks (2026-12-22):

| Check | Result |
|-------|--------|
| Both screens in Cemu 2.6: list, filters, detail, shiny, the − button, and both languages | Correct |
| Quick movements through the list, in Cemu 2.6 | 60 fps, and no frame over 20 ms in two passes of 550. The previous version had between 0 and 17 in four passes |
| List visible, from the SD card | 0.33 to 0.38 s after SDL starts, the same as before |
| Passing over 300 Pokémon without stopping, and over 10 one by one | Only the details of the ones where it stops are asked for |
| Moving through the list with the buttons, compared with the previous version | Same selection and scroll in 89,934 frames |
| A GamePad that never leaves time for the TV, simulated on the desktop build | The TV is drawn in one of every 31 frames, and at once after − or the HOME menu |
| Ten random sessions with both screens, looking for memory errors and undefined behavior | None |

Also checked on the desktop build: no connection (the TV explains it, and Y tries again from the list), and a missing system font.

Problems found and solved:
- **The list was not smooth in the first version:** 47 of the 320 frames of a quick movement took more than 20 ms, because the picture of the TV did not fit while the icons were being decoded. The average was still 60 fps: only counting the slow frames showed it. That is why the TV gives way.
- **SDL_image could close with images still being decoded**, because each texture loader closed it. Now `main.cpp` does it once, after both have finished.

Still to check on real hardware:
- That both pictures keep the 60 fps, and that the TV does not take long to follow the GamePad.
- That the edges of the TV do not cut anything.

### Evolution chain

Goal: see the family of a Pokémon and what each one needs to evolve, and go from one to another.

What it does:
- A in the detail screen replaces the panels on the right with the family, in one column for each stage. The card on the left stays.
- Each evolution has its icon, its name, and its condition ("Nivel 16", "Piedra Agua", "Amistad, de noche"), in both languages.
- The D-pad and A, or a tap, open another member, and its family stays on the screen. B goes back to the panels, and B again to the list.
- The TV keeps showing the whole detail, so both can be seen at the same time.

Decisions:
- **The family is only requested when it is opened**, and never with the detail. It is saved in `evolutions/{number}.json` for all its members, so it is downloaded once. The details that were already saved are still valid.
- **Only the way that PokéAPI marks as default is shown.** Some evolutions have one way for each group of games, and all of them do not fit.
- **The members are always the normal species**, like in the web app. When only a regional form evolves, the condition says so ("Nivel 28, forma de Galar").
- **Opening a member that the filters hide removes the filters.** The alternative was to ignore the button.
- **The names of the 50 items and 13 moves are a table in `localization/names.cpp`**, instead of more requests.
- **Phione and Manaphy appear as not evolving:** PokéAPI has them as a family, but without a condition, because Manaphy only breeds Phione.

Checks (2026-12-22):

| Check | Result |
|-------|--------|
| The 540 families of PokéAPI | The 1025 species are in them, with the right previous stage and the same levels as the PokéAPI tables |
| The texts of the special conditions, in both languages | Read one by one, correct |
| Families of every shape, from one member to the nine of Eevee | All fit |
| First download of a family, and both screens, in Cemu 2.6 | Correct |
| Opening details and families without anything saved, in Cemu 2.6 | 60 fps, and no frame over 20 ms in three passes |
| List visible, from the SD card | 0.37 to 0.41 s after SDL starts. The previous version took 0.42 s in the same session |
| Four random sessions, looking for memory errors and undefined behavior | None |

Also checked on the desktop build: no connection (Y tries again), damaged responses, and a member hidden by the filters.

Problems found and solved:
- **An address with an unexpected format caused an overflow** when its number was read. Now it counts as missing.
- **The icons were too small** in the families with few members: the cells have three sizes.

When a new generation arrives, the items and moves that its evolutions need have to be added to `localization/names.cpp`.

Still to check on real hardware:
- That the cells of the biggest families can be tapped with a finger: they are 42 px high, about 5 mm.
- That opening a family keeps the 60 fps.

### Wiimote, Classic Controller, and Pro Controller

Goal: use the app without the GamePad in the hands.

What it does:
- The Pro Controller and the Classic Controller work like the GamePad, also with the left stick.
- The Wiimote, held upright, has 1 as X and 2 as Y. B with the D-pad up or down changes the page. With a Nunchuk, the stick moves, and C and Z change the page or the Pokémon.
- In the detail, the D-pad left and right changes the Pokémon with any controller, because the Wiimote has no ZL and ZR. With the evolutions open, it still moves between them.
- The names of the buttons on both screens are the ones of the last controller used.

Decisions:
- **All the controllers work at the same time**, up to four besides the GamePad, and nothing has to be chosen.
- **The screens do not know about controllers.** `input/wireless_controllers` turns the buttons into the same actions as the GamePad, and `input::Gamepad` joins them.
- **The TV does not change on its own.** The − button already shows the same picture on both screens.
- **Whether the D-pad changes the page is decided when it goes down**, so that releasing B first does not move the selection.
- **The button that turns a controller on does nothing else.**
- **The sticks are read by the app**, not with the emulated buttons of KPAD, which are different for each controller. A direction needs half of the way to be pressed and a third to stay pressed.
- **Out of scope:** the pointer, the rumble, and the Wiimote held sideways.

Checks (2026-12-22):

| Check | Result |
|-------|--------|
| The four kinds of controller, simulated on the desktop build, in all the screens | Correct, with the names of their buttons |
| Connecting while a button is held, disconnecting while moving, and two at the same time | Nothing is opened, and nothing keeps moving |
| Three random sessions with the four controllers, looking for undefined behavior | None |
| What the GamePad answers to random buttons, compared with the previous version | The same in 2,000,000 frames |
| Pro Controller, Wiimote, and Classic Controller emulated by Cemu 2.6 | Found, each with its kind |
| Going through the list with a simulated Pro Controller, in Cemu 2.6 | 60 fps, and no frame over 20 ms |
| List visible, from the SD card | 0.36 to 0.40 s after SDL starts, the same as before |

The buttons were simulated inside the app: nobody has pressed the ones of a controller emulated by Cemu, or of a real one, yet.

Still to check on real hardware:
- That each controller is found, also when it is turned on with the app open or when it changes its extension.
- The direction and the distance of the sticks.
- That their HOME button opens the menu, and that they still work after closing it.

### Pictures of the detail

Added on 2026-12-23, after version 0.1.0, here and in the PS Vita version at the same time. The detail can show the same four pictures as the web app.

- **One button for all of them:** X (1 on the Wiimote), or tapping the picture. It goes through the Home model, shiny, Sugimori, and Global Link, in the order of the web app and without the ones that the Pokémon does not have. For a Pokémon that only has the first two, it works as before.
- **The choice stays when the Pokémon changes,** decided by the author. The ones that do not have that picture show the Home model, and the next one that has it shows it again. It also stays when going back to the list, and the TV follows it. It is forgotten when the app is closed.
- **New pictures appear on their own:** the app downloads the whole list each time it starts. Today #1 to #386 have both artworks, and no alternate form has them. Only a new kind of picture needs a change in the app.
- **White frame for Sugimori:** those are JPEG files with a white background, which would look cut out over the card. Removing the background could also remove the white parts of the drawing.
- **Artworks are reduced to 512 pixels** (`kMaximumImageSize` in `gfx/texture_loader.cpp`), the size of the Home models, by the worker thread that decodes them. They have up to 1000 pixels, which would take almost 4 times the memory and the time to upload.
- **Only the chosen picture is downloaded,** also for the neighbors. While it loads, the Home model stays if it was already there; otherwise, the icon is shown. The Home model is only downloaded to replace a picture that fails.
- **A texture that is scaled no longer gets a dark line in its corners:** `Renderer::createRoundedRect` starts from transparent white instead of transparent black. It was seen in the white frame on the Vita.

The new files are `ui/pokemon_pictures.{h,cpp}`, the same in both repositories.

| Check, in Cemu 2.6 with scripted buttons | Result |
|------------------------------------------|--------|
| The four pictures of Pikachu, with X and with a tap, on the GamePad and on the TV | Correct |
| Sugimori in #386, next to #387, which does not have it, and back | Sugimori, Home, and Sugimori |
| Back to the list with Sugimori chosen, and another Pokémon | The TV and the detail show its Sugimori |
| Button 1 of a simulated Wiimote | Next picture, and the text says "1: Imagen" |

Still to check on real hardware:
- [ ] How long an artwork takes to appear, and whether the change of Pokémon stays smooth meanwhile.

### Other forms

Added on 2026-12-23, after version 0.1.0, here and in the PS Vita version at the same time. It is the "Varieties" section of the web app: the detail shows the species and all its alternate forms, and any of them can be opened.

- **A panel in the place of the ones of the detail,** like the evolutions. It opens and closes with Y (2 on the Wiimote), and A or a tap opens a form. The panel stays open, so that the forms can be compared. The button only appears when the Pokémon has other forms, and changing to one that has none closes the panel.
- **The same button tries again after a connection error,** which goes first: while there is an error in the detail, the button of the forms is not there.
- **99 more forms than the ones of the filters** (Rotom, Deoxys, Giratina, the caps of Pikachu...), decided by the author. They only appear in this panel: the list and its filters are the same as before. They are `otherForms()` in `api/known_forms.cpp`, with the pictures and types of PokéAPI. When the Poochydex API has one of them, its data goes first; today it has 5.
- **Left out on purpose:** the forms that look the same as another one (the totems, the meteors of Minior in other colors, Zygarde with Power Construct...) and 16 without a Home model, like the cosplay Pikachu and the builds of Koraidon and Miraidon. The web app shows many of them with a placeholder picture.
- **Opening a form does not change the filters.** `PokemonSelection` can show a Pokémon that the filter hides, and the list keeps its species selected. The previous and next ones are the neighbors of that species.
- **Names:** the ones of PokéAPI, which lacks 15 in Spanish. 13 of those were taken from the community (WikiDex and Pokémon GO Hub), and the females of Basculegion and Oinkologne are called like the ones that PokéAPI does have. All are in `localization/names.cpp`, like the rest.
- **Seven caps of Pikachu only have the Home model,** so there the button of the pictures disappears.

The size of the cells depends on how many forms there are: from 2 to 6 in most cases, 8 for Minior, and 10 for Pikachu. The new files are `ui/forms_panel.{h,cpp}`, the same in both repositories.

| Check, in Cemu 2.6 with scripted buttons | Result |
|------------------------------------------|--------|
| Charizard, Rotom, Darmanitan, Oricorio, Minior, and Pikachu: open the panel, move, and open a form | Correct, also on the TV |
| Next Pokémon from Mega Charizard X, and back to the list | Squirtle, without the panel or its button |
| Button 2 of a simulated Wiimote, and a tap on a form | Correct |
| All the species with the code of the app, on a desktop build | 213 have other forms, no form is repeated, and all have a name, a type, and a Home model |
| 6000 random steps over the selection, the filters, and the forms, on the same build | No errors |
| The 297 pictures of the 99 forms, asked to PokéAPI | All exist, except the 7 shiny caps already left out |

Still to check on real hardware:
- [ ] How long the models of the panel take to appear, and whether moving stays smooth meanwhile.

### Cries

Added on 2026-12-23, after version 0.1.0, here and in the PS Vita version at the same time. The detail plays the same two cries as the web app.

- **One button for both,** decided by the author: L on the GamePad and on the Classic and Pro Controllers, ↑ on the Wiimote, or tapping the speaker of the card. With a panel open, ↑ moves between its cells, so the Wiimote has to close it first. It plays the old cry, then the current one, and so on. The ones without an old cry repeat the current one.
- **The current cry plays on its own when a Pokémon is shown,** asked for by the author on the same day; the web app only plays it with its buttons. It is immediate when the detail opens. When the Pokémon changes inside the detail, also from the evolutions or the forms, it waits 0.4 s (`CryPlayer::playSoon`), so that the ones that are only passed by are neither heard nor downloaded.
- **The cry stops** when the Pokémon changes or when the detail is closed.
- **The speaker is between the height and the weight,** and the types moved up 10 pixels to give it room. It turns yellow while it plays, and the text below says which cry it is, or why it does not play. It is not on the TV: there, the same button changes the page of the list.
- **The files are the ones of PokéAPI** (`cryUrl` in `api/pokeapi.cpp`), about 14 KB each. All the Pokémon and forms of the app have the current one. The old one exists up to #649 and for the forms 10001 to 10024 (`hasOldCry`).
- **Their names lie:** all of them end in `.ogg`, but 78 are MP3 and 24 are WAV. `audio/sound_decoder` looks at the contents. SDL reads the WAV files, and two small decoders inside the repository read the others: stb_vorbis and dr_mp3, in `third_party/`. They need no package, and both repositories have the same ones.
- **Downloaded when they are going to play,** and saved in `cries/`, so that they also play offline. After a failure, the same button connects again.
- **SDL sends the sound to the TV and to the GamePad** (`audio/speaker`). It is opened when the app starts, because of the music of the loading screen: the Wii U plays it until the app opens its own audio. In version 0.1.0, which has no sound, it never stopped. The author found it on a real Wii U on 2026-12-23, and it does not happen in Cemu.

The sound that SDL gives to the console was recorded and compared with the original files.

| Check, in Cemu 2.6 with scripted buttons | Result |
|------------------------------------------|--------|
| Pikachu (MP3), Charizard (Ogg), Mega Charizard X (MP3), and Heat Rotom (its old cry is WAV) | The same sound as the file |
| Current, old, and current again; with L, with a tap, and with a simulated Wiimote | Correct |
| Changing Pokémon and closing the detail in the middle of a cry | It stops |
| ↑ on the Wiimote with the forms open | It moves, and nothing plays |
| The 1962 cries in Ogg and MP3, decoded on the Mac | All of them, from 0.2 to 3.8 s. The slowest takes 6 ms there |
| The 24 cries in WAV | Only their headers: all have 16 bits and one channel, like the one of Heat Rotom, which was played in Cemu |
| 236,000 damaged files, looking for undefined behavior and invalid memory accesses | No errors |
| On its own: opening the detail, the next Pokémon, a member of the evolutions, and a form | The current cry of each one, once |
| Six Pokémon in a row, and ZR held down for 2 s | Only the last one is heard |
| L before the 0.4 s have passed; closing the detail before they have passed | It plays at once and only once; nothing plays |
| Frames above 20 ms when the detail opens and the first cry plays | None |

Still to check on real hardware:
- [ ] That the music of the loading screen stops when the app starts.
- [ ] That it is heard on the TV and on the GamePad, without noise, and at a good volume.
- [ ] What happens with the sound when the HOME menu opens in the middle of a cry.

### Background music

Added on 2026-12-23, after version 0.1.0, here and in the PS Vita version at the same time.

- **The song is "Lofi Hip Hop Loop", by omfgdude** (https://opengameart.org/node/94031), chosen by the author. It is CC0, so it can be published with the app; the music of the games cannot. It lasts 2:08 and it was made to be repeated. It is `data/music.ogg`, exactly as it was downloaded, embedded in the executable: the package grows from 4.0 to 5.4 MB.
- **The user can have another one:** `music.ogg` or `music.mp3` in `SD:/poochydex/`, up to 20 MB, because the whole file stays in memory. One that cannot be read is ignored, and the song of the app plays.
- **In the list, Y on the GamePad and on the Classic and Pro Controllers, 2 on the Wiimote stops it and plays it again.** It is on the first time, and the choice is saved (`musicOff` in `settings.json`). When it comes back, it goes on from where it was. After a failure, that button tries again, as always, and the control of the bar only works with a tap: that is why it loses the name of the button.
- **One output for everything** (`audio/speaker`): SDL can only open the audio of the Wii U once, so the callback mixes the music and the cry. The music plays at half of its volume, and at a fifth of it during a cry. Every change takes a moment, without clicks.
- **It is decoded on its own thread** (`audio/music_stream`), which keeps 2 seconds ready. The thread where SDL asks for the sound has a stack of 32 KB on the Wii U, too small for the MP3 decoder.
- **It stops while the HOME menu is open** (`App::setSoundPaused`), and so does a cry.
- **The name of the selected Pokémon is cut with "…"** when it does not fit next to the controls of the list, which now need more room.

The sound that SDL gives to the console was recorded and compared with the song.

| Check, in Cemu 2.6 with scripted buttons | Result |
|------------------------------------------|--------|
| The song of the app, and an MP3 on the SD card while the list moves without stopping | The same as the file, without gaps |
| A cry over the music | It goes down and comes back |
| Y and 2 on a simulated Wiimote; the choice after starting the app again | Correct |
| The window hidden for a moment, like with the HOME menu | Silence, and it goes on from the same point |
| Frames above 20 ms when the detail opens, in three runs | 2, 0, and 0 |
| The song of the app and an MP3, decoded on the Mac and played over the loop | They start again without a gap or a jump |
| 9000 damaged songs, looking for undefined behavior | No errors |

Still to check on real hardware:
- [ ] The volume of the music next to the cries, on the TV and on the GamePad.
- [ ] That it stops with the HOME menu and comes back, and that it never cuts while many pictures load.

### Pokédex entries of all the games

Added on 2026-12-23, after version 0.1.0, here and in the PS Vita version at the same time. The detail only had the most recent entry; the web app has all of them in a table.

- **A panel with the list of games,** decided by the author, in the place of the ones of the detail. It has every game whose Pokédex has the Pokémon, from the oldest to the most recent one: 38 for Pikachu, and 15 for half of the species. It opens with ↓ on the D-pad, on every controller, or by tapping the entry; the left stick does not open it. Pokémon with only one entry do not have the control.
- **The entry of the marked game is below the list,** in the same place as in the detail. Moving to a game, or tapping it, is enough to choose it: A and B close the panel, and both keep it.
- **The choice stays when the Pokémon changes,** like the picture. The ones that are not in that game show their most recent entry, and the next one that is in it shows it again. It is forgotten when the app is closed. The TV shows the same entry, without the list.
- **No new download:** PokéAPI sends all the entries in the response of the species, which the app already asked for. The details saved by version 0.1.0 only have the last one: they are shown at once, and completed when there is a connection. Without one, they stay as they are.
- **The texts are cleaned** (`joinLines` in `api/pokeapi.cpp`): the old games split them in lines and pages, and also some of their words. In Spanish, "capu-" and "llo" become "capullo", but "casco-calavera" keeps its hyphen; in English, all the hyphens at the end of a line belong to the word. 11 Spanish texts still have a hyphen in the middle of a word, like "agi-tar": PokéAPI has them like that.
- **The names of the 38 games** are the official ones, from the tables of PokéAPI, in `localization/names.cpp`.

The new files are `ui/games_panel.{h,cpp}` and `ui/pokedex_entries.{h,cpp}`, the same in both repositories.

| Check, in Cemu 2.6 with scripted buttons | Result |
|------------------------------------------|--------|
| Pikachu: open the panel with a tap, tap a game, move, and close it | Correct, and the TV shows the same entry |
| The next Pokémon, the language, and the picture, with the panel open | It stays open, with the same game or the most recent one |
| ↓, A, and B on a simulated Wiimote | Correct |
| The 33,604 texts of the 1025 species, in both languages, read by the code of the app on the Mac, against the tables of PokéAPI | All correct, in order, and the same after saving and reading them |
| All those texts, measured with the font of the app | They fit in 3 lines or less |
| A detail saved by version 0.1.0 | Shown at once, and saved again with all its entries |
| Frames above 20 ms when the panel opens and moves | None |

Checked in Vita3K with the same code: Pokémon with one and two entries, old details without a connection, and the error inside the panel.

Still to check on real hardware:
- [ ] That the games can be tapped with a finger when there are more than 24: their cells are the smallest of the app.

## 9. Pending work

The author tested the app on a real Wii U on 2026-12-22 and decided to publish it as a normal release. What is marked below was done after it.

### Details to confirm on a real Wii U

The app works on the console, but the result of each check was not written down. Each phase has its own list under "Still to check on real hardware". The most important:
- [ ] The list, the filters, and both screens keep the 60 fps. This is the biggest risk: the console is slower than Cemu on a modern computer.
- [ ] The console font does not cut any text, and has ♀, ♂, and the arrows ← → ↑ ↓.
- [ ] The buttons at the bottom and the biggest evolution families can be tapped with a finger.
- [ ] The Wiimote, the Nunchuk, the Classic Controller, and the Pro Controller connect, their sticks move to the right side, and their HOME button opens the menu.
- [ ] How long the first opening takes, and what happens without a network.

The icon of the Wii U Menu was added on 2026-12-22 (`assets/icon.png`): the one of the web app, over the color of the panels.

The splash screens were added on 2026-12-22, after version 0.1.0: `TVSPLASH` (`assets/splash_tv.png`, 1280x720) and `DRCSPLASH` (`assets/splash_gamepad.png`, 854x480) in `wut_create_wuhb`. The system shows them while it loads the app, before any code of the app runs.
- They have the same design as the banner of the Homebrew App Store: the drawing of the icon, the name, and the cards of the list.
- The only text of the app in them is its name: the picture is fixed, so it cannot follow the language.
- They add 0.8 MB to the `.wuhb`, which goes from 3.1 to 3.9 MB.
- [ ] See them on a real Wii U, on both screens.

### Releases

Version 0.1.0 was published on 2026-12-22, as a normal release.

- Each GitHub release has two files: `poochydex_u.wuhb` and `THIRD_PARTY_LICENSES.txt`. There is no zip with a `wiiu` folder: copying it with Finder can replace the one of the SD card, with Aroma inside.
- The name of the `.wuhb` never changes. With another one, an update would appear twice in the Wii U Menu.
- The `.elf` of each release is kept apart, because it is needed to read the addresses of a crash.
- The published versions keep using the Poochydex API: its current fields cannot be removed or renamed.
- The license file was made from the texts that devkitPro installs with each library, plus the ones of the code inside SDL and SDL_image, wut, and Newlib. libjpeg-turbo is not in it because the app does not link it.

The code of the project is under the MIT License (`LICENSE`), chosen on 2026-12-22. It does not cover the Pokémon names and images, including the icon.

### Later: what the web app has and this one does not

Easier, because almost everything comes in responses that the app already downloads. The details saved on the SD card do not have it, so they would have to be downloaded again:
- [ ] Japanese name.
- [ ] Egg groups. Their official names in both languages need a table.
- [ ] Regional Pokédex numbers.
- [x] Pokédex entries of the other games: see "Pokédex entries of all the games" in section 8.
- [x] Sugimori and Global Link art: see "Pictures of the detail" in section 8.

More work:
- [x] Varieties of the Pokémon: see "Other forms" in section 8.
- [ ] Sprite gallery.
- [x] Cries: see "Cries" in section 8.
- [ ] Locations.
- [ ] Moves, with one of the two options of section 4.

Still out of scope: camera scan, login, hunts, music, profile, and CRUD screens.

### Data of the Poochydex API

- [x] Types, generations of the forms, and the 28 missing forms: corrected in the API on 2026-12-22. The app shows them without an update.
- [ ] The rest of the data, mostly pictures, is also corrected in the API, not here. The whole list is in `docs/observaciones-datos-pokemon.md` of the repository of the API, made on 2026-12-22. It has more than section 8.

## 10. PS Vita port (in its own repository)

Started on 2026-12-22 in `poochydex-vita`, whose `PLAN.md` has the decisions, the risks, and the stages.

The shared files keep the same names and folders in both repositories. A fix, a new name, or a change in the API has to be made in both.

## 11. Open questions

- Whether to move the heavy PokéAPI aggregation (moves, abilities) into the Poochydex API to reduce requests from the console.
