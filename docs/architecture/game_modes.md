# Modos de juego y compilación condicional

## Regla de producto

El modo TCG y el modo clásico (No-TCG) **no pueden coexistir en una misma
partida guardada**. El modo se elige al crear una nueva partida y no cambia
después (`TcgMode_SetEnabled` lo bloquea en HnS cuando
`TCG_PROGRESS_MODE_CHOSEN` está fijado).

En `MODE_BOTH` ambos modos están presentes en el binario y se eligen al iniciar
una nueva partida. En modo single (`MODE_CLASSIC_ONLY` o `MODE_TCG_ONLY`) el
modo activo es constante de compilación.

En `MODE_BOTH`, el selector de modo se muestra al arrancar antes del copyright
si no existe partida guardada, o después de pulsar **New Game** si ya existe una
(antes del discurso de nueva partida). En builds single-mode el selector no se
muestra y se conserva el flujo de modo fijo. El laboratorio de New Bark ya no
ofrece la pregunta TCG/clásico: solo entrega el mazo TCG si el save ya es TCG.

## Macros

Cabecera implementada en `include/config/game_mode.h`:

```c
#define MODE_CLASSIC_ONLY 1
#define MODE_TCG_ONLY     2
#define MODE_BOTH         3

#ifndef GAME_MODE_SUPPORT
#define GAME_MODE_SUPPORT MODE_BOTH
#endif
```

Consultar `include/game_mode.h` para los helpers `GameMode_IsTcg()`,
`GameMode_IsClassic()`, `GameMode_HasBoth()`.

Build:

```sh
make hns GAME_MODE_SUPPORT=MODE_BOTH
make hns GAME_MODE_SUPPORT=MODE_TCG_ONLY
make hns GAME_MODE_SUPPORT=MODE_CLASSIC_ONLY
```

`Makefile` transforma la variable en `-DGAME_MODE_SUPPORT=...` y usa un
directorio de objetos distinto por modo para evitar mezclar objetos compilados
con macros diferentes.

El build normal usa `build/hns` y produce `pokehns.gba`. El build de
diagnóstico (`make hns -j12 TCG_DEBUG_LOGS=1`) usa `build/hns-tcgdebug` y
produce `pokehns-tcgdebug.gba`, de modo que alternar entre ambos no borra ni
recompila los objetos del otro. La compilación C pasa por
`tools/ccache/cc1-wrapper.sh` (ccache si está disponible; `CCACHE=0` fuerza el
`cc1` original). Los datos de mapa/JSON no reescriben salidas sin cambios para
evitar recompilaciones en cascada.

## Estado de migración

- Creada la infraestructura `GAME_MODE_SUPPORT` y `GameMode_Is*`.
- Migradas las llamadas de runtime `Tcg_IsModeEnabled()` de los módulos de
  juego a `GameMode_IsTcg()`; `Tcg_IsModeEnabled()` queda en `src/tcg_save.c`
  como lectura del save y la implementación de `MODE_BOTH` de `game_mode.c`.
- En `MODE_TCG_ONLY` / `MODE_CLASSIC_ONLY`, `GameMode_IsTcg()` /
  `GameMode_IsClassic()` son macros constantes (`include/game_mode.h`) para
  que las ramas del modo ausente se plieguen en compilación.
- `Makefile` excluye `src/tcg%.c` y `src/tcg/%.c` cuando
  `GAME_MODE_SUPPORT=MODE_CLASSIC_ONLY`. Los pocos símbolos TCG que aun así
  referencian hooks inalcanzables del código compartido se resuelven con
  `src/mode_classic_tcg_compat.c` (stubs de compatibilidad; sólo se compila en
  `MODE_CLASSIC_ONLY`).
- `src/tcg_progress.c` ya no incluye `data/tcg_decks.h` (los decks son
  propiedad de `src/tcg.c`), evitando definiciones duplicadas de
  `gDefaultDecks`/`gDefaultDeckCount`.

### Limitaciones conocidas

- `MODE_TCG_ONLY` mantiene compilados los archivos compartidos del engine y
  los presentadores clásicos; la exclusión de éstos es por ramas muertas
  (`GameMode_IsTcg()` constante) y no por filtro de Makefile. El binario resultante
  es funcional, pero el ahorro de ROM es menor que en `MODE_CLASSIC_ONLY`.
- `MODE_CLASSIC_ONLY` usa stubs para referencias TCG inalcanzables; si se
  añade un símbolo TCG nuevo llamado desde código clásico compartido hay que
  regenerar `src/mode_classic_tcg_compat.c`.
- El harness nativo se valida en `MODE_BOTH` (`2720 checks, 0 failures`); los
  builds single-mode se validan por compilación/enlazado completo.
- Los tres builds escriben el mismo `pokehns.gba`/`pokehns.elf`, por lo que
  deben ejecutarse en secuencia y reconstruir `MODE_BOTH` al final si se quiere
  dejar el artefacto por defecto.

## Qué significa cada modo

| Modo | TCG (`src/tcg*`) | Clásico | Save |
|---|---|---|---|
| `MODE_BOTH` | Compilado y activo según save | Compilado y activo según save | `gSaveBlock3Ptr->tcg.modeEnabled` |
| `MODE_TCG_ONLY` | Compilado siempre activo | Código de presentación/ramas clásicas excluidas | Modo TCG forzado en nueva partida |
| `MODE_CLASSIC_ONLY` | Código TCG excluido del binario | Siempre activo | Modo clásico forzado |

## Clasificación de código

- **Compartido**: mundo, guardado base, engine de batalla, movimientos, mapas,
  audio base, UI genérica.
- **TCG-only**: `src/tcg*.c` de reglas/UI/datos TCG, gráficos/sonidos TCG,
  presentadores TCG, binders/decks TCG, healthbox singles TCG, HandView TCG.
- **Clásico-only**: presentación clásica de batalla (textbox/healthbox dobles),
  party menu clásico, pantallas clásicas de resumen/PC/mochila no usadas por
  TCG, ramas de modo clásico de esos sistemas.

Los archivos vanilla enormes se migran por seams: primero `GameMode_IsTcg()`
centraliza la decisión, después se extraen módulos TCG a `src/modes/tcg` o
`src/tcg/ui`, y finalmente se envuelven bloques clásicos con
`#if GAME_MODE_HAS_CLASSIC`.

## Validación

Resultados del build `make hns -j12` tras la Fase 7 (simplificación):

| Modo | Resultado | EWRAM | IWRAM | ROM |
|---|---|---|---|---|
| `MODE_BOTH` | OK + harness `2720 checks, 0 failures` | 259892 B (99.14%) | 28556 B (87.15%) | 32396484 B (96.55%) |
| `MODE_TCG_ONLY` | OK | 259868 B (99.13%) | 28556 B (87.15%) | 32324932 B (96.34%) |
| `MODE_CLASSIC_ONLY` | OK (con `mode_classic_tcg_compat.c`) | 257976 B (98.41%) | 28244 B (86.19%) | 32006468 B (95.39%) |

`tools/check_tcg_maintainability.py` también pasa. Las filas single-mode
corresponden a la última validación específica de esos modos; a partir de ese
punto el flujo de trabajo solo recompila `MODE_BOTH`.

Nota: si un build single-mode reutiliza un `build/hns-<modo>/objects.rsp`
antiguo tras cambiar el filtrado de fuentes del Makefile, hay que borrarlo
para regenerar la lista de objetos.

CI debe compilar las tres variantes y ejecutar el harness nativo en cada una.
Además, un chequeo de símbolos debe verificar que `MODE_CLASSIC_ONLY` no
contiene símbolos TCG exclusivos y `MODE_TCG_ONLY` no contiene presentadores
clásicos excluidos.
