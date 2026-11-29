# Demiurge parallel worker brief (read fully before touching code)

Demiurge is an original god-sandbox in the WorldBox genre: C++20, SDL3, OpenGL, Dear ImGui, repo `~/Projects/demiurge` (you work in your own git worktree of it). Features are adapted from the public Official Worldbox Wiki as ORIGINAL code, names and pixel art; never copy the game's assets, code or text. `README.md` and `PLAN.md` describe what exists (PLAN.md is long: grep it, do not read it all).

## Save tokens: use the code graph, not blind file reads
A knowledge graph of `src/` exists at `/home/angiras07/Projects/demiurge/graphify-out/` (graph.json, GRAPH_REPORT.md). At the start run `cp -r /home/angiras07/Projects/demiurge/graphify-out ./graphify-out` in your worktree, then ask with `graphify query "<question>"` (BFS context), `graphify path "A" "B"`, `graphify explain "Name"`. Use it to find where a mechanic lives, then read only the few lines you need (Read with offset/limit, grep -n). Core nodes: World (398 edges), App, Creature, Village, Power, Rules, Kingdom, Trait. Do not read whole large files (World.hpp, Civ.cpp, App.cpp are thousands of lines).

## Build, test, look
- Build: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j8 2>&1 | grep -E "error" -A4 | head -30` (filter with `error`, NOT ` error ` with spaces: the colon form once hid compile errors). New .cpp files are picked up automatically (GLOB, re-run cmake).
- Sprites: edit `tools/pixel_*.py` (hand-drawn letter grids, palette `BP` in pixel_buildings.py; `tools/pixel_tools.py` has the Cv drawing helpers for 16px tool icons: tool('name') -> assets/sprites/i_<name>.png), run `python3 tools/pixel_art.py export`, then `cp -ru assets build/`. Every new tool/power needs an icon named after the lower-cased tool name with spaces->underscores; every new building a sprite.
- Verify headlessly: `./build/demiurge --selftest`; `./build/demiurge --headless --seed S --size 256x256 --do "script" --ticks N` prints a report (STATE, LORE, ENGINES lines); script verbs are in `src/main.cpp runScript` and power names; `--screenshot out.png --zoom Z --at X,Y --hide-ui --warmup T` then Read the PNG to check visuals. Chance-based worlds: set `rules.ages=false, rules.events=false` in tests. A handy populated test world: nine 8-person groups, see `/tmp/claude-1000/-home-angiras07/6358b9c6-2333-488b-b364-a71a5af3a322/scratchpad/mk.sh` (prints a `--do` script).
- BALANCE: after your changes run 3 seeds (11, 12, 14) headless 40000 ticks on that world and compare villages/kingdoms in the `CIV` line with `git stash`-free reasoning: a new mood/damage/loss term once wiped out every realm. If worlds collapse, tone your terms down.

## Rules of the shared codebase (parallel workers will be merged by the lead)
1. Commit only on your worktree branch. NEVER push, never touch `main`, never edit `PLAN.md`, `README.md`, `WIKI_IDEAS.md`, `.claude/`.
2. Your notes go in `notes/W<n>.md` (what you built, files, script verbs, test aids, what is NOT done, SAVE-CHANGE yes/no). The lead folds them into PLAN.md.
3. Do NOT bump `kSaveVersion` (the lead bumps once at the end). If you change a saved struct, add the fields to Save.cpp's archive and say so in your notes.
4. Ids are partitioned so merges do not collide. Your block (W = your worker number):
   - Powers: ids 225+5*(W-1) .. +4, in `src/sim/PowersW<W>.cpp` (`kPowerNamesW<W>` script verbs, `powersW<W>` switch). Define `constexpr Power P_NAME = Power(id);` in your own cpp or a header you create. Tool entries go in the `TL_POWER` table in App.cpp (one line each, add them next to the existing last entries). The main `Power` enum must stay < 100, ids 100-224 are taken.
   - Buildings: ids 120+10*(W-1) .. +9. Saved/validated already; sprite for building id N is `b_xN` (add `BART['b_xN']` in a tools/pixel_*.py). Placement: write your own helper (see `World::raiseSpawner` in Spawners.cpp); drawing is automatic.
   - Statuses: you own `ST_W<W>A` and `ST_W<W>B` (reserved in the Status enum): RENAME them to real names, and fill their entries in `kStatusNames`/`kStatusHelp` (World.cpp) and add an icon `case` in `drawStatusIcons` (App.cpp). Need more than two statuses? ask via your notes, do not add enum entries.
   - NEW creature kinds are forbidden this round (the Kind enum order must match the KindDef table; parallel edits would corrupt it). Reuse existing kinds.
   - Selftests: put them in `src/selftest/SelftestW<W>.cpp` (`bool selftestW<W>()`, print what failed and return false). Do not edit the main selftest.
   - Achievements: do not edit `Achievements.*`; write the chronicle line your feature logs so it can be matched later (put the exact strings in your notes).
5. Determinism: new yearly/rare passes must not shift the world rng for unrelated events; pick with `cataRand(uint32_t(seed), uint32_t(tick), id)` where possible. Never read per-village counts that are "recounted every village step, not saved" (bonfires, towers, wells...) from per-creature code. Derived caches that change behaviour must be saved or rebuilt in `World::syncCaches()`.
6. Power ids >= 100 and Build powers: bigPower dispatch is already wired for your block. Mood changes go through `World::bump(c, delta)`. Logs through `addLog(text, x, y)`.
7. Keep every feature visible or inspectable (an icon, an inspector/village/realm panel line, a chronicle line) and give each a script verb or test aid so it can be checked headlessly.
8. Quality bar: it must compile warning-free enough, pass `--selftest`, and not slow the headless run noticeably. Fix what you break. Finish with `git add -A && git commit` on your branch (message: what + "Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>").

## Final report (your last message, under 300 words)
Branch name, list of features built (one line each), files touched, script verbs / test aids, anything not done or risky, and the balance numbers you measured.
