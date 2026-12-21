# Poochydex U

Native Wii U port of the Poochydex web app (Angular). C++17 homebrew built with devkitPPC + wut, packaged as a `.wuhb`.

**Read [PLAN.md](PLAN.md) first:** it holds the full project context (origin, analysis of the Angular app, decisions and their reasons, Phase 0 results, detailed next steps).

## Workflow

- **Build after every change.** The user tests the generated `.wuhb` directly in Cemu, so every change must end with a successful build:
  ```bash
  export DEVKITPRO=/opt/devkitpro DEVKITPPC=/opt/devkitpro/devkitPPC
  cmake -S . -B build      # only on first run or when CMakeLists.txt changed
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

- **Never block the main loop.** Every network call (`http::get`) runs on a worker thread; the main loop only draws and services `WHBProcIsRunning()` (HOME button).
- The WHB console is not thread-safe: always print and draw while holding `consoleMutex`.
- The WHB console font does not support UTF-8: on-screen text must be plain ASCII until the move to SDL2_ttf (Phase 1).
- HTTPS: root certificates (`data/cacert.pem`, Mozilla bundle) are embedded in the executable. **Do not remove** `CURLOPT_CAPATH = nullptr` in `source/net/http.cpp`: devkitPro's libcurl defaults to a system folder the app cannot read, which fails with `CURLE_SSL_CACERT_BADFILE` (77).
- `libcurl.pc` does not declare brotli: it is linked separately in `CMakeLists.txt`.
- On exit: call `http::requestAbort()` and `join()` worker threads before releasing resources.
- `.clangd` strips GCC-only PowerPC flags so the editor can use `build/compile_commands.json`; it does not affect the build.

## Structure

```
source/
  main.cpp            main loop (currently: Phase 0 network tests)
  net/http.{h,cpp}    curl wrapper: GET into memory, User-Agent, certificates, cancellation
data/cacert.pem       embedded root certificates (refresh from https://curl.se/ca/cacert.pem)
```

Planned for the next phases: `api/` (PoochyDex API and PokéAPI), `cache/` (SD card), `gfx/` (SDL2), `ui/` (screens).

## Data sources

- List: own API `https://poochy-dex-api-node-js.vercel.app/api/pokemon` (1025 Pokémon, `data[]` with `number`, `name`, `type`, `type2`, `generationId`, `sprites`).
- Detail: PokéAPI `https://pokeapi.co/api/v2/pokemon/{name}` and `/pokemon-species/{name}`. Skip the `moves` array when parsing: it is most of the payload.
- Sprites: PNG/JPEG on `i.imgur.com` (128×128 icon, 512×512 Home model). Requires a `User-Agent`.

## Plan

Summary only; details in [PLAN.md](PLAN.md).

- [x] **Phase 0**: HTTPS + JSON in a console against all three hosts.
- [ ] **Phase 1**: SDL2 list (grid, icons loaded in the background, cache in `fs:/vol/external01/poochydex/`).
- [ ] **Phase 2**: detail screen (sprite, types, abilities, stats, Pokédex entry).
- [ ] **Phase 3**: filters, es/en language toggle, touchscreen, dual screen, evolution chain.
- Out of scope for now: moves, locations, cries, camera, login, hunts, music, profile.
