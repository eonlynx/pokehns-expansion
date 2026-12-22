# Inventario base de la migración TCG

Documento de trazabilidad de la Fase 0. No implica cambios funcionales en el juego.

## Referencias

- Repositorio origen: `pokeemerald-expansion-tcg`, rama `tcg`, HEAD `3ff3f379d4936ef6e808d0d61a59b8ae61af478b`.
- Commit inicial TCG: `e314dd3435ad15998d7878bfa975e0287502beb9`.
- Rango auditado: `e314dd3435ad15998d7878bfa975e0287502beb9^..3ff3f379d4936ef6e808d0d61a59b8ae61af478b` (285 commits).
- Repositorio destino: `pokehns-expansion`, rama de trabajo `feature/tcg-port`.
- Base destino / etiqueta `pre-tcg-port`: `167aa6d537b109bb229c231ddce4616974c4da71`.
- Estado de compilación de línea base: **pendiente**; la ejecución de los cuatro builds se omitió temporalmente por indicación del usuario antes de continuar.

## Resumen

- Archivos nuevos en origen: **137**.
- Archivos compartidos modificados en origen: **107**.
- Archivos eliminados o renombrados en el rango: **0**.
- Total de rutas afectadas por la rama TCG: **244**.

### Nuevos por subsistema

- API TCG: 13
- Audio: 51
- Build/otros: 1
- Constantes TCG: 1
- Datos/tablas TCG: 4
- Documentación: 6
- Herramientas Python: 33
- Motor/sistema TCG: 14
- Soporte GBS: 3
- Tests: 11

### Compartidos por subsistema

- Audio: 2
- Batalla compartida: 28
- Build/otros: 6
- Constantes TCG: 8
- Datos/tablas TCG: 6
- Herramientas Python: 5
- Mundo/historia: 2
- Scripts/datos compartidos: 2
- Sistema compartido: 48

## Archivos generados o derivados

| Archivo | Origen | Productor |
|---|---|---|
| `include/constants/tcg_cards.h` | Nuevo | `tools/generate_tcg_data.py` |
| `src/data/tcg_cards.h` | Nuevo | `tools/generate_tcg_data.py` |
| `src/data/tcg_decks.h` | Nuevo | `tools/generate_tcg_data.py` |
| `src/data/trainer_tcg_decks.h` | Nuevo | `tools/generate_tcg_data.py` / `tools/generate_trainer_variant_decks.py` |
| `src/data/trainer_variant_decks.h` | Nuevo | `tools/generate_trainer_variant_decks.py` |
| `tools/trainer_deck_selection.txt` | Nuevo | `tools/generate_trainer_variant_decks.py` |
| `tools/unused_deck_cards.txt` | Nuevo | `tools/generate_tcg_data.py` / `tools/generate_species_surrogates.py` |
| `tools/tcg_moves_mechanics_check.txt` | Nuevo | `tools/update_moves_and_items.py` |
| `tools/vanilla_vs_tcg_items.txt` | Nuevo | `tools/update_moves_and_items.py` |
| `src/data/moves_info.h` | Compartido | `tools/update_moves_and_items.py` (debe preservar entradas HnS) |
| `src/data/items.h` | Compartido | `tools/update_moves_and_items.py` (debe preservar entradas HnS) |
| `src/data/trainer_variant_decks.h` / mapeos FRLG | Nuevo | Sujeto a adaptación HnS; los `.party` no se regeneran ni reemplazan |

## Archivos nuevos

| Ruta | Subsistema |
|---|---|
| `asm/macros/gbs.inc` | Build/otros |
| `docs/tcg.md` | Documentación |
| `docs/tcg_icons_and_animations.md` | Documentación |
| `docs/tcg_music_plan.md` | Documentación |
| `docs/tcg_overhaul.md` | Documentación |
| `docs/tcg_phase0_baseline.md` | Documentación |
| `docs/tcg_phase4_checklist.md` | Documentación |
| `include/constants/tcg_cards.h` | Constantes TCG |
| `include/gbs.h` | Soporte GBS |
| `include/tcg.h` | API TCG |
| `include/tcg_attack_rules.h` | API TCG |
| `include/tcg_bench_ui.h` | API TCG |
| `include/tcg_card_icons.h` | API TCG |
| `include/tcg_cursor.h` | API TCG |
| `include/tcg_field.h` | API TCG |
| `include/tcg_flow.h` | API TCG |
| `include/tcg_hand.h` | API TCG |
| `include/tcg_message.h` | API TCG |
| `include/tcg_mon.h` | API TCG |
| `include/tcg_trainer_rules.h` | API TCG |
| `include/tcg_turn.h` | API TCG |
| `include/tcg_visual.h` | API TCG |
| `sound/songs/tcg/mus_tcg_boop.s` | Audio |
| `sound/songs/tcg/mus_tcg_boosterpack.s` | Audio |
| `sound/songs/tcg/mus_tcg_cardpop.s` | Audio |
| `sound/songs/tcg/mus_tcg_challengehall.s` | Audio |
| `sound/songs/tcg/mus_tcg_club1.s` | Audio |
| `sound/songs/tcg/mus_tcg_club2.s` | Audio |
| `sound/songs/tcg/mus_tcg_club3.s` | Audio |
| `sound/songs/tcg/mus_tcg_credits.s` | Audio |
| `sound/songs/tcg/mus_tcg_credits_tcg1.s` | Audio |
| `sound/songs/tcg/mus_tcg_deckmachine.s` | Audio |
| `sound/songs/tcg/mus_tcg_duelthemeclubmaster.s` | Audio |
| `sound/songs/tcg/mus_tcg_duelthemeclubmember.s` | Audio |
| `sound/songs/tcg/mus_tcg_duelthemegrandmaster.s` | Audio |
| `sound/songs/tcg/mus_tcg_duelthemegrking.s` | Audio |
| `sound/songs/tcg/mus_tcg_duelthemegrleader.s` | Audio |
| `sound/songs/tcg/mus_tcg_duelthemegrmember.s` | Audio |
| `sound/songs/tcg/mus_tcg_fanfare1.s` | Audio |
| `sound/songs/tcg/mus_tcg_fanfare2.s` | Audio |
| `sound/songs/tcg/mus_tcg_fort1.s` | Audio |
| `sound/songs/tcg/mus_tcg_fort2.s` | Audio |
| `sound/songs/tcg/mus_tcg_fort3.s` | Audio |
| `sound/songs/tcg/mus_tcg_fort4.s` | Audio |
| `sound/songs/tcg/mus_tcg_gamecenter.s` | Audio |
| `sound/songs/tcg/mus_tcg_gamecenterpoweron.s` | Audio |
| `sound/songs/tcg/mus_tcg_grandmastercupchampion.s` | Audio |
| `sound/songs/tcg/mus_tcg_grblimp.s` | Audio |
| `sound/songs/tcg/mus_tcg_grcastle.s` | Audio |
| `sound/songs/tcg/mus_tcg_grchallengecup.s` | Audio |
| `sound/songs/tcg/mus_tcg_groverworld.s` | Audio |
| `sound/songs/tcg/mus_tcg_hallofhonor.s` | Audio |
| `sound/songs/tcg/mus_tcg_herecomesgr.s` | Audio |
| `sound/songs/tcg/mus_tcg_imakuniblack.s` | Audio |
| `sound/songs/tcg/mus_tcg_imakunired.s` | Audio |
| `sound/songs/tcg/mus_tcg_ishihara.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchdraw.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchloss.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchstartclubmaster.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchstartgrandmaster.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchstartgrexecs.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchstartgrleader.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchstartmember.s` | Audio |
| `sound/songs/tcg/mus_tcg_matchvictory.s` | Audio |
| `sound/songs/tcg/mus_tcg_medal.s` | Audio |
| `sound/songs/tcg/mus_tcg_overworld.s` | Audio |
| `sound/songs/tcg/mus_tcg_pausemenu.s` | Audio |
| `sound/songs/tcg/mus_tcg_pcmainmenu.s` | Audio |
| `sound/songs/tcg/mus_tcg_pokemondome.s` | Audio |
| `sound/songs/tcg/mus_tcg_ronald.s` | Audio |
| `sound/songs/tcg/mus_tcg_sting.s` | Audio |
| `sound/songs/tcg/mus_tcg_titlescreen.s` | Audio |
| `sound/songs/tcg/mus_tcg_titlescreen_tcg1.s` | Audio |
| `src/data/gbs.h` | Soporte GBS |
| `src/data/tcg_cards.h` | Datos/tablas TCG |
| `src/data/tcg_decks.h` | Datos/tablas TCG |
| `src/data/trainer_tcg_decks.h` | Datos/tablas TCG |
| `src/data/trainer_variant_decks.h` | Datos/tablas TCG |
| `src/gbs.c` | Soporte GBS |
| `src/tcg.c` | Motor/sistema TCG |
| `src/tcg_attack_rules.c` | Motor/sistema TCG |
| `src/tcg_bench_ui.c` | Motor/sistema TCG |
| `src/tcg_card_icons.c` | Motor/sistema TCG |
| `src/tcg_cursor.c` | Motor/sistema TCG |
| `src/tcg_field.c` | Motor/sistema TCG |
| `src/tcg_flow.c` | Motor/sistema TCG |
| `src/tcg_hand.c` | Motor/sistema TCG |
| `src/tcg_message.c` | Motor/sistema TCG |
| `src/tcg_mon.c` | Motor/sistema TCG |
| `src/tcg_trainer_cards.c` | Motor/sistema TCG |
| `src/tcg_trainer_rules.c` | Motor/sistema TCG |
| `src/tcg_turn.c` | Motor/sistema TCG |
| `src/tcg_visual.c` | Motor/sistema TCG |
| `test/tcg/bench_attack_allowlist.json` | Tests |
| `test/tcg/non_regression_checklist.tsv` | Tests |
| `test/tcg/reference_crosscheck_baseline.json` | Tests |
| `test/tcg/tcg_catalog.c` | Tests |
| `test/tcg/tcg_effects_attacks.c` | Tests |
| `test/tcg/tcg_effects_baseline.c` | Tests |
| `test/tcg/tcg_flow.c` | Tests |
| `test/tcg/tcg_invariants.c` | Tests |
| `test/tcg/tcg_powers.c` | Tests |
| `test/tcg/tcg_render_baseline.c` | Tests |
| `test/tcg/tcg_trainers.c` | Tests |
| `tools/audit_config.py` | Herramientas Python |
| `tools/audit_tcg_card_text.py` | Herramientas Python |
| `tools/audit_tcg_data.py` | Herramientas Python |
| `tools/audit_tcg_dead_code.py` | Herramientas Python |
| `tools/audit_tcg_effect_parity.py` | Herramientas Python |
| `tools/audit_tcg_effect_phase.py` | Herramientas Python |
| `tools/audit_tcg_flow_invariants.py` | Herramientas Python |
| `tools/audit_tcg_h4_invariants.py` | Herramientas Python |
| `tools/audit_tcg_hand_anim.py` | Herramientas Python |
| `tools/audit_tcg_move_flow.py` | Herramientas Python |
| `tools/audit_tcg_non_regression.py` | Herramientas Python |
| `tools/audit_tcg_powers.py` | Herramientas Python |
| `tools/audit_tcg_reference_baseline.py` | Herramientas Python |
| `tools/audit_tcg_render_lifecycle.py` | Herramientas Python |
| `tools/audit_tcg_rules_parity.py` | Herramientas Python |
| `tools/audit_tcg_single_source.py` | Herramientas Python |
| `tools/audit_tcg_slots.py` | Herramientas Python |
| `tools/audit_tcg_trainer_animations.py` | Herramientas Python |
| `tools/audit_tcg_turn_messages.py` | Herramientas Python |
| `tools/generate_species_surrogates.py` | Herramientas Python |
| `tools/generate_tcg_data.py` | Herramientas Python |
| `tools/generate_trainer_deck_map.py` | Herramientas Python |
| `tools/generate_trainer_variant_decks.py` | Herramientas Python |
| `tools/port_tcg_music.py` | Herramientas Python |
| `tools/run_tcg_audits.py` | Herramientas Python |
| `tools/run_tcg_tests.py` | Herramientas Python |
| `tools/tcg_asm_parser.py` | Herramientas Python |
| `tools/tcg_species_fallback.py` | Herramientas Python |
| `tools/trainer_deck_selection.txt` | Herramientas Python |
| `tools/unused_deck_cards.txt` | Herramientas Python |
| `tools/update_moves_and_items.py` | Herramientas Python |
| `tools/update_retreat_move.py` | Herramientas Python |
| `tools/validate_all_decks.py` | Herramientas Python |

## Archivos compartidos modificados

| Ruta | Subsistema |
|---|---|
| `.gitignore` | Build/otros |
| `Makefile` | Build/otros |
| `asm/macros/m4a.inc` | Build/otros |
| `audio_rules.mk` | Build/otros |
| `data/battle_scripts_1.s` | Scripts/datos compartidos |
| `data/maps/PalletTown_ProfessorOaksLab_Frlg/scripts.inc` | Mundo/historia |
| `data/maps/ViridianCity_Frlg/scripts.inc` | Mundo/historia |
| `data/sound_data.s` | Scripts/datos compartidos |
| `include/battle_anim.h` | Batalla compartida |
| `include/battle_controllers.h` | Batalla compartida |
| `include/battle_gfx_sfx_util.h` | Batalla compartida |
| `include/battle_interface.h` | Batalla compartida |
| `include/battle_main.h` | Batalla compartida |
| `include/battle_message.h` | Batalla compartida |
| `include/battle_scripts.h` | Batalla compartida |
| `include/battle_util.h` | Batalla compartida |
| `include/config/battle.h` | Batalla compartida |
| `include/config/fishing.h` | Sistema compartido |
| `include/config/general.h` | Sistema compartido |
| `include/config/item.h` | Sistema compartido |
| `include/config/overworld.h` | Sistema compartido |
| `include/config/pokedex_plus_hgss.h` | Sistema compartido |
| `include/config/pokemon.h` | Sistema compartido |
| `include/config/pokerus.h` | Sistema compartido |
| `include/config/save.h` | Sistema compartido |
| `include/config/species_enabled.h` | Sistema compartido |
| `include/config/summary_screen.h` | Sistema compartido |
| `include/constants/battle.h` | Constantes TCG |
| `include/constants/battle_end_turn.h` | Constantes TCG |
| `include/constants/battle_move_effects.h` | Constantes TCG |
| `include/constants/battle_move_resolution.h` | Constantes TCG |
| `include/constants/battle_string_ids.h` | Constantes TCG |
| `include/constants/global.h` | Constantes TCG |
| `include/constants/item.h` | Constantes TCG |
| `include/constants/species.h` | Constantes TCG |
| `include/gba/m4a_internal.h` | Sistema compartido |
| `include/global.h` | Sistema compartido |
| `include/item.h` | Sistema compartido |
| `include/m4a.h` | Sistema compartido |
| `include/party_menu.h` | Sistema compartido |
| `include/pokemon_storage_system.h` | Sistema compartido |
| `include/reshow_battle_screen.h` | Sistema compartido |
| `include/text.h` | Sistema compartido |
| `map_data_rules.mk` | Build/otros |
| `sound/song_table.inc` | Audio |
| `sound/voice_groups.inc` | Audio |
| `src/battle_anim.c` | Batalla compartida |
| `src/battle_anim_mons.c` | Batalla compartida |
| `src/battle_bg.c` | Batalla compartida |
| `src/battle_controller_oak_old_man.c` | Batalla compartida |
| `src/battle_controller_opponent.c` | Batalla compartida |
| `src/battle_controller_player.c` | Batalla compartida |
| `src/battle_controllers.c` | Batalla compartida |
| `src/battle_end_turn.c` | Batalla compartida |
| `src/battle_gfx_sfx_util.c` | Batalla compartida |
| `src/battle_gimmick.c` | Batalla compartida |
| `src/battle_interface.c` | Batalla compartida |
| `src/battle_main.c` | Batalla compartida |
| `src/battle_message.c` | Batalla compartida |
| `src/battle_move_resolution.c` | Batalla compartida |
| `src/battle_script_commands.c` | Batalla compartida |
| `src/battle_setup.c` | Batalla compartida |
| `src/battle_stat_change.c` | Batalla compartida |
| `src/battle_util.c` | Batalla compartida |
| `src/battle_util2.c` | Batalla compartida |
| `src/berry.c` | Sistema compartido |
| `src/data/battle_move_effects.h` | Datos/tablas TCG |
| `src/data/items.h` | Datos/tablas TCG |
| `src/data/moves_info.h` | Datos/tablas TCG |
| `src/data/party_menu.h` | Datos/tablas TCG |
| `src/data/trainers.party` | Datos/tablas TCG |
| `src/data/trainers_frlg.party` | Datos/tablas TCG |
| `src/event_object_movement.c` | Sistema compartido |
| `src/field_effect.c` | Sistema compartido |
| `src/field_player_avatar.c` | Sistema compartido |
| `src/item.c` | Sistema compartido |
| `src/item_icon.c` | Sistema compartido |
| `src/item_menu.c` | Sistema compartido |
| `src/item_menu_icons.c` | Sistema compartido |
| `src/item_use.c` | Sistema compartido |
| `src/m4a.c` | Sistema compartido |
| `src/m4a_1.s` | Sistema compartido |
| `src/move.c` | Sistema compartido |
| `src/new_game.c` | Sistema compartido |
| `src/overworld.c` | Sistema compartido |
| `src/party_menu.c` | Sistema compartido |
| `src/pokeball.c` | Sistema compartido |
| `src/pokedex.c` | Sistema compartido |
| `src/pokemon.c` | Sistema compartido |
| `src/pokemon_icon.c` | Sistema compartido |
| `src/pokemon_storage_system.c` | Sistema compartido |
| `src/pokemon_summary_screen.c` | Sistema compartido |
| `src/reshow_battle_screen.c` | Sistema compartido |
| `src/scrcmd.c` | Sistema compartido |
| `src/script_pokemon_util.c` | Sistema compartido |
| `src/shop.c` | Sistema compartido |
| `src/start_menu.c` | Sistema compartido |
| `src/strings.c` | Sistema compartido |
| `src/text.c` | Sistema compartido |
| `src/trainer_card.c` | Sistema compartido |
| `src/util.c` | Sistema compartido |
| `tools/learnset_helpers/make_teaching_types.py` | Herramientas Python |
| `tools/learnset_helpers/make_tutors.py` | Herramientas Python |
| `tools/mapjson/mapjson.cpp` | Herramientas Python |
| `tools/preproc/c_file.cpp` | Herramientas Python |
| `tools/trainerproc/main.c` | Herramientas Python |
| `trainer_rules.mk` | Build/otros |

## Notas de alcance

- Los archivos nuevos se importan en fases; este inventario no autoriza a copiar los `.party` ni a sustituir tablas generadas sin revisión.
- Las rutas de `sound/songs/tcg/` corresponden a recursos de audio y se portarán en la fase de presentación.
- Cualquier comprobación de build de línea base debe completarse antes de cerrar la Fase 1, según el plan acordado.
