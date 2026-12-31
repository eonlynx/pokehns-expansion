# Modos de juego y compilación condicional

## Regla de producto

El modo TCG y el modo clásico (No-TCG) **no pueden coexistir en una misma
partida guardada**. El modo se elige al crear una nueva partida y no cambia
después (`TcgMode_SetEnabled` lo bloquea en HnS cuando
`TCG_PROGRESS_MODE_CHOSEN` está fijado).

En `MODE_BOTH` ambos modos están presentes en el binario y se eligen al iniciar
una nueva partida. En modo single (`MODE_CLASSIC_ONLY` o `MODE_TCG_ONLY`) el
modo activo es constante de compilación.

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

## Estado de migración

- Creada la infraestructura `GAME_MODE_SUPPORT` y `GameMode_Is*`.
- Migradas las llamadas de runtime `Tcg_IsModeEnabled()` de los módulos de
  juego a `GameMode_IsTcg()`; `Tcg_IsModeEnabled()` queda en `src/tcg_save.c`
  como lectura del save y la implementación de `MODE_BOTH` de `game_mode.c`.
- Siguiente paso: aislar por archivo/bloque con `GAME_MODE_HAS_TCG` y
  `GAME_MODE_HAS_CLASSIC`, y excluir fuentes TCG en `MODE_CLASSIC_ONLY`.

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

CI debe compilar las tres variantes y ejecutar el harness nativo en cada una.
Además, un chequeo de símbolos debe verificar que `MODE_CLASSIC_ONLY` no
contiene símbolos TCG exclusivos y `MODE_TCG_ONLY` no contiene presentadores
clásicos excluidos.
