# TCG native host harness

This directory contains the versioned native harness for the pure TCG modules
ported in Phase 2. It replaces the untracked `build/tcg_host_test` artifact
from the source repository.

## What is tested

`main.c` runs the original native baseline checks (961 checks in the ported
snapshot, including the 542+ checks from the source baseline):

- hand bounds and card conservation;
- turn ownership and rival-first opening;
- flow guard deadline/progress contracts;
- field-action ID uniqueness;
- Trainer card conservation, selector lists and cancellation;
- status immunity and Trainer rules;
- attack-rule metadata and damage scaling;
- catalog/Power source invariants;
- Phase 4C GB Sounds correlation: all 51 TCG GBS song files build/link through
  `sound/songs/tcg`, `gTcgGBSSongTable` maps the HnS music IDs to TCG headers
  only in TCG mode when `FLAG_SYS_GBS_ENABLED` is set by the GB Player item, the
  non-TCG `gGBSSongTable` stays identical to master, the exact correlation table
  in `docs/tcg_phase4c_music_correlation.md` matches the code, and the standard
  `gSongTable` stays untouched;
- Phase 4C battle-animation guards for TCG singles coordinates, absent/recycled
  battler species bounds, general-animation fallback and completion cleanup;
- non-TCG isolation regressions: the summary `Lv` prefix, vanilla bag L/R
  pocket switching, mode-aware GB Sounds table selection, and the TCG-only
  battler resync/sprite reload in `ReshowBattleScreenAfterMenu`.

The compile list includes the pure logic modules:

- `src/tcg_hand.c`
- `src/tcg_turn.c`
- `src/tcg_field.c`
- `src/tcg_trainer_rules.c`
- `src/tcg_trainer_cards.c`
- `src/tcg_flow.c`
- `src/tcg_attack_rules.c`

`src/tcg.c` and `src/tcg_mon.c` are ported engine sources but are not linked
into this host executable; their save/UI/battle integration points belong to
Phases 3 and 4 and are represented here by the minimal stubs in `stub/` and
`main.c`. The source repository's old Gen-2+ -> Gen-1 surrogate mapping is not
used by the engine or these tests; HnS trainer decks will use native Gen-1
assignment in Phase 5 and native Gen-2+ cards in the future.

## Run

From the repository root:

```sh
python3 test/tcg_host/run_tests.py
```

or, with a host `gcc` on `PATH`:

```sh
make -C test/tcg_host run
```

Output goes to the ignored `build/tcg_host_test/` directory; the harness
sources and stubs are the only tracked artifacts. No GBA toolchain or ROM build
is invoked.
