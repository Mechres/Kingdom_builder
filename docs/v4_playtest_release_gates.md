# V4 Playtest Package v2 & Release Gates

This document defines the **playtest package v2 workflow** and objective V4 readiness gates.

## 1) Playtest Package v2

Create a tester-ready bundle from repository root:

`./scripts/playtest-package-v2.ps1 -Triplet x64-mingw-dynamic -Config Release`

Generated artifacts:

- `build\playtest_v2\bin\kingdom_builder.exe`
- `build\playtest_v2\bin\*.dll` runtime dependencies
- `build\playtest_v2\assets\sprites\...`
- `build\playtest_v2\docs\v4_playtest_release_gates.md`
- `build\playtest_v2\docs\README.md`
- `build\playtest_v2\feedback\BUG_REPORT_TEMPLATE.txt`
- `build\playtest_v2\PLAYTEST_QUICKSTART.txt`
- `build\kingdom_builder_playtest_v2.zip`

## 2) Objective V4 Release Gates

All gates below must pass before V4 is considered release-ready.

### Gate A - Performance baseline

- On a 15-minute representative run, frame time remains stable with no sustained degradation.
- No severe stutter spikes that make placement/combat controls unreliable.
- Camera movement and zoom remain responsive during peak settlement activity.

Status: `PASS / FAIL`  
Notes:

### Gate B - UX clarity baseline

- New player can complete core loop (place economy buildings, progress age, handle first wave) without confusion blockers.
- HUD messages and overlays remain readable and non-overlapping during busy states.
- Core interactions (build, remove, research, save/load, pause) have clear visible feedback.

Status: `PASS / FAIL`  
Notes:

### Gate C - Save/load reliability

- Manual save + load roundtrip preserves resources, building placements, research state, population, and objectives.
- Repeat save/load for at least 5 consecutive cycles in one session without corruption.
- Re-launch the executable and load a prior save successfully.

Status: `PASS / FAIL`  
Notes:

### Gate D - Balance sanity

- Early game cannot trivialize resource pressure with a single dominant build order.
- Midgame progression to Bronze/Iron is achievable without hidden dead-ends.
- Failure states remain recoverable in typical play (unless player fully neglects food/stability/combat).

Status: `PASS / FAIL`  
Notes:

### Gate E - Crash-free baseline

- Zero crashes during a minimum 30-minute playtest session.
- Zero crashes across focused scenario runs: onboarding flow, research path, combat wave handling, save/load stress.
- No blocker-severity defects open for boot, input, simulation tick, or persistence.

Status: `PASS / FAIL`  
Notes:

## 3) V4 Readiness Checklist

- [ ] Gate A passed
- [ ] Gate B passed
- [ ] Gate C passed
- [ ] Gate D passed
- [ ] Gate E passed
- [ ] Playtest package v2 generated and shared with testers
- [ ] Bug reports triaged with blocker/major/minor labels

## 4) Storefront / Release Promotion Deferment

Storefront page setup and outward release promotion remain **intentionally deferred** until art and visual asset quality reaches the project target level.  
Current priority remains gameplay quality, reliability, and readability through V4 playtest iteration.
