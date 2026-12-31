# Mantenibilidad y reglas para nuevo código TCG

## Reglas de dependencia

- `src/tcg*.c` de reglas/modelo no incluye headers de UI (`window.h`, `sprite.h`,
  `text.h`, `bg.h`) salvo en módulos `tcg/ui`.
- Las vistas (`tcg_battle_ui`, `tcg_message`, `card_view`, `hand_view`) no
  llaman a `TcgTrainerRules_*`, `TcgAttackRules_*`, `TcgField_*` ni mutan
  `gTcgBattleState`.
- Los controladores/presentadores (`battle_controller_player`, adaptadores
  `modes/...`) son el único punto que traduce reglas a UI.
- `party_menu.c` es host de la mano; no debe recibir lógica nueva de cartas.
  Las funciones de presentación de carta van a `src/tcg/ui/card_view.c` o
  `src/tcg/ui/card_transition.c`.

## Modo de juego

- Usar `GameMode_IsTcg()` / `GameMode_IsClassic()` y los macros
  `GAME_MODE_HAS_TCG` / `GAME_MODE_HAS_CLASSIC` (`include/config/game_mode.h`).
- No añadir llamadas nuevas a `Tcg_IsModeEnabled()` fuera de
  `src/tcg_save.c`/`src/game_mode.c`.
- Cualquier recurso exclusivo de un modo debe pasar por `ModeResources_*` o
  quedar bajo `#if GAME_MODE_HAS_*`.

## Render de carta

- Todo dibujo/animación de carta debe usar `CardView` y
  `TcgCardRaise_*`; no duplicar costes, Move Info, footer, dim o raise en una
  pantalla concreta.
- Flush de tilemap BG0 después de `BuildOamBuffer` y resolución de scroll en
  VBlank; nunca escribir `BG0VOFS` desde input/tareas.
- Paletas de carta y colores de cuerpo se obtienen de `TcgCardView_*`.

## Datos y validadores

- `src/data/tcg_cards.h`, `tcg_decks.h`, `trainer_tcg_decks*.h` son generados;
  no editar a mano.
- Antes de commitear cambios de datos/cartas:
  - `python tools/audit_tcg_data.py`
  - `python tools/validate_all_decks.py`
  - `python tools/check_tcg_maintainability.py`
- Tests de reglas nuevas en `test/tcg_host/main.c` (preferir comprobar
  comportamiento de APIs puras; los `strstr` quedan para contratos de
  arquitectura/build).

## Convenciones de nombres

- API pública TCG: `Tcg<Dominio>_<Acción>` (`TcgHand_GetCard`).
- UI compartida: `TcgCardView_*`, `TcgCardRaise_*`, `TcgUi_*` sólo interno.
- Evitar prefijos ambiguos (`TcgNew*`, `HandOld*`); usar nombre de módulo.

## Evolución propuesta

- Cola de eventos TCG desacoplada (`TcgEvent_OnCardPlayed`, `OnDamage`,
  `OnKnockOut`, `OnTurnStart`) para que audio/animaciones/UI no llamen
  directamente a reglas ni viceversa.
- Máquina de estados explícita de batalla (`TcgBattlePhase`) en lugar de flags
  dispersos en `gTcgBattleState`.
- Tests de integración por modo (`MODE_BOTH`, `MODE_TCG_ONLY`,
  `MODE_CLASSIC_ONLY`) en CI.
