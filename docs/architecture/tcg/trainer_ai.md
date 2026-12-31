# IA de entrenadores TCG y correspondencia con la IA clásica

## Modo clásico

Los entrenadores HnS tienen sus flags de IA clásicos en
`src/data/trainers_hns.h` (generados desde `src/data/trainers_hns.party`) y se
cargan mediante `BattleAI_SetupFlags()` → `GetTrainerAIFlagsFromId()`.
Categorías presentes en los datos HnS:

- `AI_FLAG_CHECK_BAD_MOVE`
- `AI_FLAG_BASIC_TRAINER` (`CHECK_BAD_MOVE | TRY_TO_FAINT | CHECK_VIABILITY`)
- `AI_FLAG_SMART_TRAINER`
- `AI_FLAG_SMART_TRAINER | AI_FLAG_PREDICTION`

## Modo TCG

`src/battle_controller_opponent.c` deriva un nivel TCG de esos mismos flags
(`TcgOpponent_GetAiTier()`). Las batallas salvajes usan el nivel SMART para
conservar la IA TCG existente.

| Flags clásicos | Nivel TCG | Comportamiento TCG |
|---|---|---|
| Solo `CHECK_BAD_MOVE` (o sin flags) | `BASIC` | Elige un ataque pagable al azar, usa cartas Trainer solo el 40% de las veces sin puntuarlas, adjunta energía al Active sin planificar, no retira voluntariamente, desarrolla como mucho un Basic de banca, y puede saltarse evoluciones/Powers el 50% de las veces |
| `AI_FLAG_BASIC_TRAINER` | `STANDARD` | Maximiza daño del ataque, usa Trainers con umbral de puntuación 35, energía con criterio simple (Active/tipo/daño), no retira voluntariamente; evolución/banca/powers normales |
| `AI_FLAG_SMART_TRAINER` | `SMART` | IA TCG completa: umbral Trainer 25, energía con bonus de evolución/tipo/límite, retirada estratégica, evolución/banca/powers completos |
| `AI_FLAG_SMART_TRAINER | AI_FLAG_PREDICTION` | `PREDICTIVE` | Todo lo de SMART y además umbral Trainer 20, evita gastar Trainers si ya tiene ataque letal, y prioriza adjuntar energía que desbloquea un ataque |

Así un entrenador flojo en clásico también lo es en TCG (aunque las reglas para
medir la calidad sean distintas), y los entrenadores inteligentes o con
predicción destacan más en el card duel.
