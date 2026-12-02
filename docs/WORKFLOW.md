# ForcefieldAi9 Workflow

## What it does
On every push or pull request to `main`/`master` touching `forcefield.cpp`,
the check script, or the workflow file, GitHub Actions:

1. Checks out the code (`actions/checkout@v4`).
2. Compiles with `g++ -std=c++17 -Wall -Wextra -o forcefield_test forcefield.cpp`.
3. Runs the 5D simulation smoke test and verifies the output contains
   `N-DIMENSIONAL FORCE FIELD SYSTEM v2.0`, `Particles: 3`, and
   `Simulation complete. Final time: 1.00`.

The workflow fails if the code does not compile or the simulation output
does not match — no always-pass steps.

## The character: the Fieldkeeper

Run the program with the argument `chat` (or `talk`) to open a typed
chat with the Fieldkeeper, the AI character of ForceFieldAI9. Running
it with no arguments is unchanged: the 5-dimension demo simulation,
exactly as before.

The Fieldkeeper can:

- **Talk** — typed conversation in the program's own interface.
- **Remember across runs** — `my name is ...`, `remember ...`,
  `what do you remember`, `forget ...` / `forget all`, stored in
  `forcefield_memory.txt` in the working directory.
- **Answer from bundled knowledge** — the field system, VecN, the 5
  fields, the 3 particles, and 5 dimensions, plus Saul's ecosystem
  (FoxMail, CALL-VARS, Call_VarsAI14, the three-leg hub,
  2ndOpinionAIDR, GeoFenceAI, NsonEngine, CLOAKINGC_AI,
  WebsiteEngineeringSite, Ascension Engine, New Jerusalem AI,
  BlackLawAI).
- **Hold opinions** — e.g. it disagrees that gravity is the
  strongest force, and that the shield is unbreakable, with reasons.
- **Never guess** — anything it does not know is answered exactly:
  "I do not know that yet. I will not guess."
- **Act from chat on the real simulation** — `run simulation` runs
  the real 5-dimension demo (3 particles, 5 fields, 1000 steps);
  `step` / `step 10` advances its own live simulation and reports
  the new time and positions; `status` reports live time, particle
  count, field count, and kinetic/potential energy; `list fields`,
  `list particles`, `particle 1`, and `total energy` report the live
  state; `reset` rebuilds the simulation from the start.
- **Tell the real local time** — `what time is it`.
- **State honest limits** — no microphone, camera, or speaker in
  this console build, and no network, so live news and weather are
  honestly unavailable, never invented; it points to the FoxMail
  assistant or Call_VarsAI14 for live data.

`scripts/forcefield-check.sh` includes 21 scripted chat output
checks (including the full demo run from chat), memory-file
verification, and 3 memory-across-runs checks, on top of the original
simulation smoke test.

## Local check
Run `./scripts/forcefield-check.sh` — it does the same compile + smoke test.

## Adding the workflow
Muse cannot push `.github/workflows/*` files through the GitHub API, so the
workflow file must be added manually in the GitHub web UI at
`.github/workflows/forcefield.yml`, committed directly to the default branch.
