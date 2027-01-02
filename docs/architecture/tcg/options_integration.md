# Opciones de juego en TCG y clásico

Revisión de las tres pestañas del menú (`src/option_menu.c`) y de su efecto real
en partidas TCG y clásicas. Las opciones ON/OFF de HnS se guardan invertidas
(`0` = ON, `1` = OFF); por eso el código comprueba `!challengeSettings.<flag>`
para "activada".

## Pestaña OPTIONS

| Opción | Clásico | TCG |
|---|---|---|
| `TEXT SPEED` | `GetPlayerTextSpeedDelay()` en impresores de texto | Igual; `TcgMessage_PrintInternal` usa `BattlePutTextOnWindow`, que aplica la velocidad del jugador |
| `BATTLE SCENE` | `HITMARKER_NO_ANIMATIONS` omite animaciones de ataque/estado | Igual: `Cmd_attackanimation` y `Cmd_playanimation` ya lo respetan; además `TryHandleLaunchBattleTableAnimation` omite las animaciones TCG de tabla (Trainer/Power/stats) |
| `BATTLE STYLE` | SHIFT/SET en `BattleScript_FaintedMonSendOutNew` | **Oculta del menú en TCG** (`IsItemVisible`): no existe cambio libre tras debilitar al rival |
| `BUTTON MODE` | Input global (NORMAL/LR/L=A) | Igual |
| `FOLLOWER` / `BIG FOLLOWERS` | Overworld | Igual (mismo overworld HnS) |
| `AUTORUN` / `AUTORUN (SURF)` | Overworld | Igual |
| `EASIER FISHING` | Pesca | Igual |
| `FASTER JOY` | Enfermería | Igual |
| `UNIT SYSTEM` | Pokedex/berries | Igual |
| `MATCH CALLS` | Match call | Igual |
| `FRAME` | Marco de ventanas | Igual |

## Pestaña BATTLE OPTIONS

| Opción | Clásico | TCG |
|---|---|---|
| `FAST INTRO` | Salta slide de entrada (`BattleIntroSlide*` → `BattleIntroNoSlide`) | Igual; la entrada TCG también pasa por `BattleIntroSlide*`, por lo que saltar el slide también marca `introSlideDone` y entra antes |
| `FAST BATTLES` | `Cmd_pause`/`Cmd_waitmessage` avanzan en 1 frame | Igual en scripts compartidos + `TcgMessage` reduce las esperas automáticas (`autoDelay`, hold de banner/auto-print) a 15 frames (~0.25 s) para que los mensajes sigan siendo legibles; los prompts manuales siguen esperando A |
| `BATTLE TERRAIN` | Elige fondos originales o modernos (`newBackgrounds`) | Igual; `TcgBattleBg_ApplyLayout` usa `GetBattleEnvironmentGfx`, que respeta `newBackgrounds` |
| `BATTLE UI` | Gen 3 / Gen 4 (`UseGen4BattleUI`) | **Oculta del menú en TCG** (`IsItemVisible`) y `newBattleUI` se sanea a 0 al iniciar partida TCG (`ChallengeMenu_SanitizeForTcg`): las batallas de cartas usan su propia UI y no cargan healthboxes/estética Gen4; `UseGen4BattleUI()` lee el valor directamente |
| `BALL PROMPT` | ON permite el menú de última Pokéball con R; OFF lo desactiva | Igual: se eliminó la excepción `!(BATTLE_TYPE_TCG)`, por lo que OFF también oculta el menú rápido de Pokéball y la tarjeta quick-ball en salvajes |
| `QUICK RUN` | NO / L+R+A / B→RUN / B antes de la batalla | L+R+A y B se comprueban en `BATTLE_INTRO_STATE_QUICK_RUN`, después del mensaje de encuentro y **antes** de la confirmación `Do you want to battle the wild ...?`: si se pulsan, se intenta huir sin mostrar esa confirmación. Si no se pulsan (o falla la huida), se sigue a la confirmación TCG normal. NO mantiene la confirmación tal cual. B→RUN aplica ya en combate: B mueve el foco del tablero a la tarjeta RUN de salvaje |
| `RUN PROMPT` | Muestra el aviso de huida en el texto de encuentro si QUICK RUN es L+R+A o B | Igual: TCG usa el mismo `STRINGID_INTROMSG` antes de la confirmación (`sText_WildPkmnAppearedLR/B`); ON muestra `Run? L+R+A` / `Run? Press B.`, OFF lo oculta sin desactivar el combo. Deshabilitada cuando QUICK RUN no es 1 ni 3 |

## Pestaña SOUND

| Opción | Clásico | TCG |
|---|---|---|
| `SOUND` (MONO/STEREO) | `SetPokemonCryStereo` para cries y `gbs.c` para tracks GBS | Igual; la música TCG usa `PlayBGM`/tabla GBS seleccionada por `GameMode_IsTcg()` |
| `MUSIC` | `PlayBGM`/`FadeInNewBGM` silencian BGM si está OFF | Igual; la BGM de batalla TCG se inicia por `PlayBattleBGM` → `PlayBGM` |
| `BIKE MUSIC` | Overworld (`bike.c`) | Igual |
| `SURF MUSIC` | Overworld (`field_effect.c`/`overworld.c`) | Igual |

## Notas de implementación

- `IsItemVisible()` + `InitListMenu()` en `src/option_menu.c` construyen la
  lista visible por pestaña: `BATTLE STYLE` y `BATTLE UI` no aparecen en modo
  TCG (tampoco se pueden seleccionar). Los mapas de fila visible a índice real
  (`sListItems[].id`) se usan para descripción e input.
- `CheckConditions()` mantiene el gris/deshabilitado de `RUN PROMPT` cuando
  QUICK RUN no es 1/3.
- El harness nativo comprueba estos contratos en
  `TestTcgOptionsIntegrationInHost`.
