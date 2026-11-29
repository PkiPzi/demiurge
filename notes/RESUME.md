# Parallel workers: where things stand (2026-11-28)

Merged into main: **W1** (civ and diplomacy; notes/W1.md).
Stopped mid-task, work committed as "WIP" on their own branches/worktrees (nothing pushed, not merged):

| Worker | Batch | Worktree (under .claude/worktrees/) | Branch |
|---|---|---|---|
| W2 | creatures, reproduction (pregnancy, budding, spores, dream weavers...) | agent-a246be4eccf2d36ba | worktree-agent-a246be4eccf2d36ba |
| W3 | items, coins, economy (modifiers, cursed items, thieves...) | agent-ab5d7e05f5283fe9c | worktree-agent-ab5d7e05f5283fe9c |
| W4 | world, ages, disasters, creep and enchanted biomes, borders | agent-aba4bea0a3c86b387 | worktree-agent-aba4bea0a3c86b387 |
| W5 | war: sea armies, army rules, prisoners, spies, war weariness | agent-a329554a66b7b01c3 | worktree-agent-a329554a66b7b01c3 |
| W6 | improvements: sanitizer fuzzing, speed, help window, autosave, test hygiene | agent-a95d078d0cc8ba64b | worktree-agent-a95d078d0cc8ba64b |

## How to resume CHEAPLY (do not SendMessage the old agents: that reloads their whole transcripts)
Start a FRESH agent per worker with isolation unneeded (it works inside the existing worktree directory) and a prompt of about ten lines:
1. `cd <worktree>`; `git merge main` (main now contains W1; resolve conflicts, keep both sides).
2. Read `notes/WORKER_BRIEF.md` (rules, id blocks) and, if it exists, `notes/W<n>.md`; run `git log --stat -3` and `git diff main --stat` to see what exists; do NOT re-read big files.
3. `cp -r /home/angiras07/Projects/demiurge/graphify-out ./graphify-out` and use `graphify query "..."` for code questions.
4. Build, run `--selftest`, finish the remaining items of the batch (the batch text is in the task list of the brief's section for that worker, summarised in the table above), commit, write notes/W<n>.md, report in under 300 words.
The code graph in graphify-out/ is git-ignored: rebuild it with `/graphify src --update` after merges.

## Lead's merge checklist (per worker)
`git merge <branch>` into main, fix conflicts (enum/array unions), `cmake --build`, `python3 tools/pixel_art.py export`, `--selftest`, 3-seed balance run (seeds 11, 12, 14, 40000 ticks, see WORKER_BRIEF), bump `kSaveVersion` once after the last merge, fold notes into PLAN.md, commit, push.
