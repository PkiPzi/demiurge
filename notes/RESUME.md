# Parallel workers: DONE (2026-11-29)
W1..W6 are all merged into main; kSaveVersion bumped to 62 once (W3 added Village::money/mat/alert and Order grew; W5 added War fields and VStat fields).
Per-worker details: notes/W1.md .. notes/W6.md. Rules for any future round: notes/WORKER_BRIEF.md.
Open items collected from the reports:
- W1: allies relieve by march only (no defend plot); trade bonus is food only.
- W2: buildings 130-139 unused; 5th power unused.
- W3: no personal purses; plots cost no coin; modifier help not in tooltips; buildings 140-149 unused.
- W4: no stealing-borders listing panel; rat plague still the ratking law (raccoons).
- W5: no prison building; landed soldiers stay until war ends; spies cannot cross sea.
- W6: autosave and quick-load only compiled, not run; per-window positions not remembered; headless 1024x1024 reference hash is now 1b287293e1be6a04 (forNear stale-index fix).
- Balance: after all merges, 40000-tick mk.sh worlds survive on seeds 11,12,14,15,21-24 (3-29 villages) but seeds 11 and 15 sit well below the pre-worker numbers; worth a bisect if wanted.
