# Arquitectura general del modo TCG

## Módulos actuales

| Área | Archivos | Responsabilidad |
|---|---|---|
| Datos de carta | `src/data/tcg_cards.h`, `include/constants/tcg_cards.h` | Tabla `gTcgCards[NUM_TCG_CARDS + 1]` generada por `tools/generate_tcg_data.py`. Identificadores, tipos, HP, movimientos, debilidad, retirada, textos. |
| Modelo/reglas | `src/tcg.c`, `src/tcg_attack_rules.c`, `src/tcg_trainer_cards.c`, `src/tcg_trainer_rules.c`, `src/tcg_challenges.c`, `src/tcg_evolution_rewards.c`, `src/tcg_wins.c`, `src/tcg_shiny.c` | Reglas de carta, ataques, trainers, retos, progreso, recompensas. |
| Estado de batalla | `src/tcg.c` (`gTcgBattleState`), `src/tcg_field.c`, `src/tcg_hand.c`, `src/tcg_turn.c`, `src/tcg_flow.c` | Estado de campo, mano, turnos, fases, normalización de formato singles. |
| Guardado/mundo | `src/tcg_save.c`, `src/tcg_progress.c`, `src/tcg_world.c`, `src/tcg_hns_story.c`, `src/tcg_item_sources.c`, `src/tcg_mon.c` | `TcgSaveData` en `gSaveBlock3Ptr->tcg`, milestones/recompensas de evolución/Pokédex, historia HnS, followers, decks, conversión de monstruos. |
| UI de batalla | `src/tcg_battle_ui.c`, `src/tcg_bench_ui.c`, `src/tcg_cursor.c`, `src/tcg_energy_icons.c`, `src/tcg_card_icons.c` | Board, slots, bench, energía, cursor, arte/iconos de carta y card viewer de batalla. |
| Mensajes/animación | `src/tcg_message.c`, `src/tcg_visual.c` | Cola de mensajes de batalla y cola de animaciones visuales. |
| HandView | `src/party_menu.c` (sección TCG), `src/data/party_menu.h` | Mano visual estilo bench usando el host de `party_menu`, slots, CANCEL, finger y card view de mano. |
| Integración batalla | `src/battle_main.c`, `src/battle_controller_player.c`, `src/battle_controller_opponent.c`, `src/battle_interface.c`, `src/battle_bg.c` | Hooks de flujo, controladores, healthboxes singles, fondo y ventanas TCG. |
| Integración mundo | `src/item.c`, `src/item_menu.c`, `src/pokemon_storage_system.c`, `src/pokemon_summary_screen.c`, `src/pokedex.c`, `src/challenge_menu.c`, `src/m4a.c`, etc. | Binders/decks, PC de mazos, resumen TCG, Pokédex por cartas, música. |
| Herramientas | `tools/generate_tcg_data.py`, `tools/update_moves_and_items.py`, `tools/validate_all_decks.py`, `tools/audit_tcg_data.py`, `tools/generate_hns_tcg_decks.py` | Generación y auditoría de datos TCG. |

## Flujo de datos

```text
tools/*.py + manifests
        |
        v
src/data/tcg_cards.h, tcg_decks.h, trainer_tcg_decks_hns.h
        |
        v
TcgCardInfo / gTcgCards  (solo lectura)
        |
        +--> reglas TCG (ataques, trainers, retos, turno)
        |         |
        |         v
        |    gTcgBattleState / gTcgField / gTcgHand
        |         |
        |         v
        |    controladores de batalla
        |         |
        |         v
        +--> presentadores / vistas (battle UI, message, CardView, HandView)
```

## Fronteras que deben preservarse

- `tcg_model`/reglas no debe incluir headers de ventanas, sprites ni GPU.
- Las vistas no deben incluir `tcg_trainer_rules.h` ni mutar
  `gTcgBattleState`; reciben estado de presentación o callbacks.
- El host `party_menu` no debe ser dueño de la lógica de mano/card view: debe
  actuar como contenedor de fondo/ventanas y proveer callbacks.
- `battle_controller_player`/`opponent` son el seam entre reglas y UI; el
  código TCG nuevo debe vivir en módulos propios y no añadir más ramas TCG
  profundas dentro del controller clásico.
- Los cambios de layout/paleta/animación de carta deben hacerse en `CardView` y
  `CardTransition` compartidos, no en copias por pantalla.

## Deuda histórica conocida

- `src/tcg.c` concentra demasiadas responsabilidades (ver
  `docs/archive/tcg_migration_baseline.md` para el origen).
- `src/party_menu.c` mezcla party menu clásico y HandView TCG.
- `src/pokemon_storage_system.c`, `item_menu.c`, `battle_interface.c` y
  `battle_controller_player.c` tienen ramas TCG y clásicas entrelazadas.
- quedarán módulos `tcg/ui` extraídos de forma incremental; cualquier función
  nueva debe ir en el módulo de destino, no en los monolitos.
