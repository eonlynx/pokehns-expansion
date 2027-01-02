# Guardado y selección de modo

## Estructura

- `TcgSaveData` vive dentro de `gSaveBlock3Ptr->tcg` (ver `src/tcg_save.c` e
  `include/tcg.h`).
- `InitTcgSaveData()` se ejecuta una vez al crear una nueva partida:
  inicializa `magic = TCG_SAVE_MAGIC`, deck actual por defecto, decks custom y
  follower TCG.
- `TcgSave_Get()` devuelve `&gSaveBlock3Ptr->tcg` o `NULL` si no hay save.
- `Tcg_IsModeEnabled()` devuelve `save != NULL && save->magic == TCG_SAVE_MAGIC
  && save->modeEnabled`.

## Selección de modo

- En HnS con `MODE_BOTH`, la pantalla de selección de modo (`src/mode_select.c`)
  se muestra antes del copyright solo si no hay partida guardada, o al pulsar
  **New Game** si ya existe una (antes del discurso de nueva partida). Si ya se
  eligió al arrancar sin save, **New Game** reutiliza esa elección sin volver a
  mostrar el selector. El selector entra desde blanco al arrancar y desde negro
  cuando se abre desde **New Game**.
- El selector reutiliza el fondo de isla y los Pokéball giratorios laterales;
  Arriba/Abajo mueven la selección, A confirma con `SE_SELECT` y B cancela
  cuando se abrió desde el menú principal.
- La elección queda pendiente hasta `NewGameInitData()`, que la aplica tras
  `InitTcgSaveData()`: fija `modeEnabled`, marca `TCG_PROGRESS_MODE_CHOSEN` y
  sanitiza los ajustes de desafío en TCG con `ChallengeMenu_SanitizeForTcg()`.
  Durante la intro, `ModeSelect_ApplyPendingPreview()` hace que las consultas
  de modo (como el menú de challenges del discurso) ya vean la elección nueva.
- El laboratorio de New Bark ya no pregunta el modo: si el save es TCG, el
  starter elegido entrega el mazo temático en vez del Pokémon.
- Una vez marcado el flag, `TcgMode_SetEnabled` ignora cambios.
- Cambiar de modo requiere **New Game**; no se debe intentar convertir un save
  clásico en TCG ni viceversa.

## Implicaciones para macros

- En `MODE_BOTH`, `GameMode_IsTcg()` consulta el save (misma semántica que
  `Tcg_IsModeEnabled()` actual).
- En `MODE_TCG_ONLY` / `MODE_CLASSIC_ONLY`, `GameMode_IsTcg()` devuelve
  constante; la nueva partida fija el modo directamente y no muestra elección.
- No hay compatibilidad de saves entre versiones: el proyecto está en
  desarrollo y el layout de `SaveBlock3`/`TcgSaveData`/`ChallengeSettings`
  puede cambiar sin migración. Las únicas restricciones son las capacidades de
  flash comprobadas por los `STATIC_ASSERT` de `src/save.c`.

## Otras funciones de save TCG

- Contadores de cartas: `TcgSave_GetCardCount`, `TcgSave_AddCard`,
  `TcgSave_SetCardCount`; usados por binder/mochila/decks.
- Estadísticas: `TcgSave_AddBattleStat`, `TcgSave_SetCardWonCount`,
  `TcgSave_RecordBattleStats`.
- Progreso/recompensas: flags en `progressFlags`, win milestones, evolución.
- Quick swap de decks en slots de fiesta: `TcgQuickSwap_*`.
- Ajustes de desafío TCG:
  - `TRAINER AI` (`tx_Tcg_TrainerAiTier`, por defecto `OFF`) sube el suelo de la
    IA enemiga (OFF = tier propio, SCALE = suelo por medallas, HARD = mínimo
    Smart, EXTREME = Predictive). Usa su propio campo y no reutiliza
    `TRAINER EVs` clásico.
  - `WIN MULTIPLIER` (`tx_Tcg_WinMultiplier`, por defecto x1.0) multiplica los
    `BATTLES WON` efectivos para hitos y recompensas de evolución; el resumen
    muestra el extra en azul (por ejemplo `5+5` o `5+2.5`). Usa su propio campo
    y no reutiliza `EXP. MULTIPLIER` clásico.
  - `LESS ESCAPES` se comparte con el modo clásico y aplica a las huidas de
    combates salvajes TCG.
  - `AUTO BATTLES` (`challengeSettings.autoBattles`, por defecto `OFF`) aparece
    en `OPTIONS > BATTLE OPTIONS` en ambos modos y está siempre editable (no
    depende de `RULE EDITING`). En batallas de Entrenador, una IA controla el lado del
    jugador sin abrir menús. En clásico reutiliza la IA de los rivales
    (elección de movimiento y cambio tras debilitarse). En TCG la IA rival y
    el auto-battle del jugador comparten el módulo `src/tcg_ai.c`
    (`TcgAI_*`), parametrizado por lado: evolución, básico a Banca, Poder,
    cartas de Entrenador, energía, retirada y mejor ataque se deciden con las
    mismas funciones para ambos lados; el jugador ejecuta esas decisiones con
    sus propias APIs sin abrir mano ni selectores. Los mensajes de batalla
    avanzan automáticamente sin pulsar A, igual que en recorded battles: en
    clásico mediante `gTextFlags.autoScroll` y en TCG forzando auto-avance en
    los mensajes (incluidos los manuales). En TCG la promoción tras un KO
    también es automática (también desde `TcgPlayer_StartFaintPromotionSelection`)
    y el driver espera a que terminen animaciones/mensajes antes de continuar
    para no solapar animaciones sobre el sprite del Activo. Las batallas
    salvajes siguen siendo manuales.
  - `RULE EDITING` (`tx_Features_RuleEditing`, por defecto `RECOMMENDED`)
    aparece en la pestaña `FEATURES` de ambos modos: en `RECOMMENDED` se
    mantienen los bloqueos de mitad de partida y la fila se oculta dentro de
    la partida; en `UNLOCKED` todas las filas quedan editables desde el PC
    (las dependencias entre subopciones siguen aplicando). También se puede
    alternar desde el menú de debug en Utilities → Rule Editing.
  - El resto de ajustes de IVs/EVs clásicos (`PLAYER IVs`, `TRAINER IVs`,
    `PLAYER EVs`) y `LEVEL CAP` permanecen ocultos porque las cartas no tienen
    esas estadísticas.
