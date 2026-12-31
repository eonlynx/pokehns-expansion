# UI de batalla TCG

## Capas y ventanas

- La batalla TCG usa formato singles con `TCG_BATTLE_UI_SHIFT_Y = 18`.
- Bench rival arriba, bench propio abajo, `HAND` a la izquierda y `END TURN`
  arriba a la derecha.
- `src/battle_bg.c` configura las plantillas TCG de BG/ventanas.
- `src/tcg_battle_ui.c` posee board, slots, bench, energía, cursor, mensajes y
  card viewer de batalla.
- `src/tcg_bench_ui.c` dibuja los slots de bench/healthbox TCG.
- `src/tcg_card_icons.c` gestiona iconos de carta, arte frontal y paletas de
  item.
- `src/tcg_message.c` gestiona la cola de mensajes de batalla y la ventana MSG
  (incluyendo geometría bajo la carta).
- `src/tcg_visual.c` gestiona la cola de animaciones visuales.

## Mensajes

- La ventana de mensaje comparte BG0 con el card viewer; nunca se imprime un
  aviso mientras la carta está en slide (`cardClosing`/`cardSlideVOFS` != 0).
- Los avisos bajo la carta usan una franja de 2/3 filas según contexto y
  `TcgBattleUi_MessageUnderlayNeedsBottomClip`.
- El texto de batalla usa `FONT_SMALL_NARROW`; el fondo de texto es transparente
  y el backdrop se oscurece por BLDY/BG3.

## Card viewer de batalla

- Se abre con `TcgBattleUi_OpenCard` / `OpenCardImmediate`.
- Acciones: `Play`, `Attach`, `Retreat` (según disponibilidad).
- Move Info: START alterna, eleva la carta 8 px con scroll BG0 + clip WIN0 y
  muestra descripción de dos líneas en la franja inferior.
- SELECT/EXPAND abre resumen; al volver `TcgBattleUi_ResumeCardView()` restaura
  foco/acción/movimiento/Move Info.
- Las acciones fijas de la derecha se dibujan como snapshots OAM durante la
  animación de raise y vuelven a BG0 al terminar (ver `TcgUi_FinishCardRaiseLayout`).
- El card viewer de batalla y el de mano deben converger en `CardView`.

## Paletas y dim

- El dim del tablero al abrir carta es gradual: `cardDim` 0..8 cada 5 frames,
  excluyendo paletas de carta/arte/energía/texto de mensaje.
- `TcgBattleUi_ReapplyCardDimToPalette` reaplica el dim cuando una tarea
  diferida recarga paletas de battler/board.
- Los cambios de paleta al abrir/cerrar carta no deben dejar un frame brillante
  (ver `TcgBattleUi_UpdateBlend` y `RestoreCardViewerPalettes`).

## Contrato VBlank

- `VBlankCB_Battle` llama a `TcgBattleUi_GetCardSlideVOFS()` para BG0.
- `BattleMainCB2` llama a `TcgBattleUi_FlushCardTilemap()` **después** de
  `BuildOamBuffer` y antes de texto/tareas.
- El commit de tilemap + scroll debe ser atómico (`TcgCardRaise_QueueTilemapCommit`).

## Deuda pendiente

Separar de `tcg_battle_ui.c` el board, mensajes, tema y card viewer; dejar
`tcg_battle_ui.c` como fachada/adaptador de batalla.
