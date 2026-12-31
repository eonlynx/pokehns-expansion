# HandView TCG sobre party_menu

## Propósito

La mano TCG usa la vista basada en `party_menu` tanto para la apertura (elegir
Active) como para el botón HAND en mitad de batalla. No existe ya overlay de
mano sobre batalla ni `sTcgHandNewView`.

## Host y estado

- `sViewingTcgHand` decide si `party_menu` está actuando como HandView TCG.
- El party real se respalda en `sTcgFieldPartyBackup` antes de proyectar las
  cartas de la mano en `sTcgHandMons`.
- `SyncTcgHandToPartyMenu()` construye los mons temporales desde
  `TcgHand_GetCard(i)`; `RestoreTcgFieldFromPartyMenu()` restaura el party real.
- La regla de `party_menu` TCG vive en `TcgNewHand_*` (a extraer a
  `src/tcg/ui/hand_view.c`).

## Layout

- 10 slots en 3-3-3-1 centrado, `sTcgNewHandSlotX/Y`.
- Fondo de mano de `party_menu` visible detrás del card view; no se eliminan
  cartas al abrir card view.
- CANCEL en `BG2` (ventana `sTcgHandCancelButtonWindowTemplate`), con sprite de
  pokébola OAM y fondo de botón en BG1. Al estar en BG2:
  - no le afecta el scroll BG0 del raise de carta,
  - no lo tapa la ventana MSG (Move Info/errores) que vive en BG0.
- Finger OAM sin invertir, mismo offset vertical relativo en todas las filas;
  al abrir la mano aparece sobre el primer slot; al abrir carta se desliza del
  slot a la acción.

## Card view en mano

- Reutiliza modelo de filas/descripción/paleta de batalla y `TcgCardRaise_*`.
- Acciones: `Send Out` y `View`.
- `View`/movimientos: START muestra Move Info de dos líneas y eleva la carta;
  SELECT abre el resumen del Pokémon mostrado y al volver restaura la misma
  vista (foco, acción, movimiento, modo, Move Info).
- Errores de uso se muestran en la franja inferior de la carta sin cerrarla.
- Pulsar A sobre un movimiento en el card view de mano con Move Info abierto
  inicia la misma animación de bajada de 8 frames que el card view de batalla;
  el aviso `TCG_TEXT_HAND_MOVES` ("You can't use moves from your hand!") se
  imprime cuando la carta ya ha bajado, igual que el aviso de movimientos
  rivales en batalla. Así la velocidad coincide y el scroll BG0 no arrastra el
  mensaje fuera de la franja inferior.
- En las casillas de la mano, el código de carta queda alineado con el texto
  de HP de las casillas de bench (`slotY + 3`) y la línea de tipo (`STAGE 1`,
  `ITEM`, etc.) se imprime más separada (`y = 12`).
- El dim del fondo es gradual por paletas (0..8 en pasos de 5 frames),
  excluyendo las paletas del card view (MSG, energía/costes, panel/acciones y
  paletas de arte/finger).

## Recursos no-TCG

En HandView no se cargan recursos exclusivos del party menu clásico:
`LoadHeldItemIcons`, `LoadPartyMenuAilmentGfx`, `sSpriteSheet_MenuPokeballSmall`,
copias de paletas de cajas 4..12, borde de ventana/paletas 13..15,
`sPartyMenuBoxes`; el buffer de tiles del fondo se libera tras la DMA. Cualquier
recurso nuevo del host debe respetar esta separación.

## Deuda pendiente

Extraer el bloque HandView de `party_menu.c` a un módulo propio y dejar el
party menu clásico con un adaptador mínimo.
