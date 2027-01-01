# Flujo del ciclo de batalla TCG

## Estado principal

`gTcgBattleState` es el estado de batalla TCG. Campos relevantes por flujo:

- `pendingTrainerCard`, `pendingTrainerTarget`, `pendingHandCardIndex`:
  selección de objetivo/uso de Trainer.
- `pendingFieldCard`, `pendingFieldAction`, `pendingFieldCardIndex`: colocación
  de básicos, evolución o acción de campo pendiente.
- `activeMonPlaced`: en la apertura, hasta colocar el Active no se permite
  cancelar la mano (`HandleChooseMonCancel` muestra error beep).
- `pcStorageMode`: modo del PC TCG (`customDecks`, `viewOnly`, edición).
- `gTcgField`: slots activos/bench, energía, estado de cada slot.
- `gTcgHand`: cartas en mano.
- `gTcgBattleState` también guarda estado de efectos pendientes (sniper de
  bench, promoción de debilitado, etc.).

## Fases de una batalla

1. **Preparación / formato**
   - `TcgBattle_NormalizeFormat()` fuerza formato singles 1v1 (el engine clásico
     soporta dobles/multi).
   - `InitTcgBattleState()` inicializa estado TCG.
   - `InitTcgSaveData()` crea el bloque de guardado TCG al iniciar nueva partida.

2. **Apertura**
   - Se reparte mano inicial (`TcgHand_*`).
   - Si `!activeMonPlaced`, la mano visual (HandView) se abre en modo selección
     de Active. Solo se aceptan básicos (`sText_TcgBasicForActive`) y Cancel
     está rechazado.
   - `TcgNewHand_TrySendOut` valida reglas y deja `pendingFieldAction` /
     `pendingFieldCard` para que el controlador coloque la carta.

3. **Turno**
   - `BeginTcgTurn(side)` inicializa contadores/fases.
   - `GenerateTurnEnergy(side)` rellena la Energy Zone solo si está vacía; una energía sin usar persiste con el mismo tipo hasta que se adjunta (`AttachTurnEnergyToSlot`).
     (`TcgBattleUi_RevealGeneratedEnergy`).
   - El controlador del jugador/rival procesa acciones:
     - jugar carta / evolucionar / unir energía / retirar / atacar / pasar.
   - `RunPokemonCheckup()` y efectos de estado se aplican al final/checkup.
   - Estados especiales se reflejan con `TcgStatus_*` y healthbox TCG.

4. **Daño / debilitados**
   - Daño en `TcgCard_Damage`/reglas de ataque actualiza HP del Pokémon/carta.
   - `Tcg_ResolveFaints` marca slots debilitados; `TcgPromotion_*` gestiona
     elegir/promover bench; `TcgHandleDirectFaints` y
     `Tcg_HandleFaintedMonActions` se integran en el flujo de batalla.
   - Si no quedan Pokémon, la batalla termina (`TcgWinMilestone_*`,
     `TcgSave_RecordBattleStats`).

5. **Cierre**
   - Se actualizan estadísticas/contadores de cartas y recompensas de evolución
     si aplica.
   - `Task_ClosePartyMenu` / controladores devuelven al overworld o a la
     siguiente batalla según flujo HnS.

## HandView y CardView dentro del flujo

- **Apertura (Active)**: se entra a `OpenHandPartyMenuInBattle()` desde el
  controlador; HandView usa `sViewingTcgHand = TRUE`.
- **Mitad de batalla**: el botón HAND abre la misma vista; Cancel cierra y
  devuelve a la batalla.
- **Card view**: al pulsar A sobre un slot ocupado se abre el card view
  (acciones `Send Out`/`View`, movimientos, Move Info con START, summary con
  SELECT).
- **Resumen**: SELECT guarda `sTcgNewCardSaved*`, sale del party menu con
  `exitCallback = CB2_ShowPokemonSummaryScreen`; al volver se reabre la misma
  carta/acción/movimiento/modo/Move Info (`sTcgNewCardReopenAfterSummary`).
- **Errores**: se muestran en la franja inferior del card view
  (`TcgNewHand_ShowCardMessage`) sin cerrar la vista; CANCEL permanece visible.

## Invariantes de UI/estado

- La mano TCG vive **exclusivamente** en `party_menu` (no overlay sobre
  batalla).
- El card view de mano comparte datos/descripciones/paleta y transición de
  carta con batalla, pero no el host de ventanas.
- El estado de batalla no debe ser leído directamente por las vistas para
  decidir reglas; el presentador/adaptador traduce a estado visual.

## Puntos de fallo conocidos a vigilar

- `Tcg_IsModeEnabled()` depende de `gSaveBlock3Ptr` y del `magic`; cualquier
  llamada antes de inicializar save debe ser segura.
- Los cambios de modo en nueva partida bloquean el save; no asumir que se puede
  alternar TCG/clásico en caliente.
- La ventana MSG del card view en hand comparte filas con CANCEL: CANCEL debe
  permanecer en BG2 (prioridad fija) para no ser tapado por Move Info/errores.
- Cualquier cambio de scroll BG0 debe usar commit atómico y flush diferido
  (`TcgCardRaise_*`/`CardView`) para no repetir el bug de “último pixel” o
  “carta que baja”.
