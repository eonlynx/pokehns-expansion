# Ranking de items no-TCG reemplazados en modo TCG

Documento generado a partir de `tools/tcg_item_sources_manifest.json` (mapa manual y estático por ubicación/fuente y por carta).

- Total de ubicaciones no-TCG reemplazadas por cartas TCG: **778**.
- Total de cartas TCG (Trainer/Supporter) que reciben esas ubicaciones: **50**.
- Cada ubicación aparece una sola vez (778 ubicaciones únicas) y los conteos por carta reproducen exactamente el ranking filtrado no-TCG: `54, 45, 31, 30, 29, 28, 27, 27, 26, 26, 25, 25, 24, 24, 24, 23, 21, 21, 19, 19, 14, 13, 12, 11, 11, 10, 9, 9, 9, 9, 9, 8, 8, 8, 7, 7, 7, 7, 7, 7, 6, 6, 6, 5, 5, 4, 4, 4, 4, 4` (total **778**).
- Criterio de exclusión aplicado antes de reemplazar: no se reemplazan berries, Poké Balls, TMs/HMs, Key Items, objetos de uso exclusivo en campo, objetos sin efecto en batalla/resumen/held (Nugget, Pearl, Heart Scale, Stardust, etc.), **Rare Candy**, **Fluffy Tail**, **Exp. Candy L** ni **ninguna piedra evolutiva** (Fire, Water, Thunder, Leaf, Ice, Sun, Moon, Shiny, Dusk y Dawn Stone).
- Sí siguen siendo reemplazables `King's Rock`, `Oval Stone`, `Magmarizer`/electirizer y demás objetos de evolución que no sean piedras, además de los objetos de batalla/soporte habituales. Las ubicaciones de los items excluidos quedan como objetos reales en TCG y no-TCG.
- `POKé RECEIVER` (label interno `Pokeball`, ID 426) ocupa el puesto **13** del ranking TCG por apariciones en decks (14 decks, 30 copias) y tiene **24 ubicaciones reemplazadas**. `MASTER RECEIVER` (`MasterBall`, ID 423) ocupa el puesto **15** (13 decks, 23 copias) y tiene **24 ubicaciones reemplazadas**. `BILL'S PC` (`BillsComputer`, ID 422) tiene **4 ubicaciones reemplazadas**.

## Ranking de items no-TCG por número de ubicaciones reemplazadas

| Puesto | Item no-TCG | Apariciones no-TCG reemplazadas | Cartas TCG resultantes (ubicaciones) |
|---:|---|---:|---|
| 1 | `ITEM_REVIVE` (REVIVE) | 54 | BILL [Bill] (38), DEFENDER [Defender] (6), PLUSPOWER [PlusPower] (7), IMAKUNI? [ImakuniCard] (2), REVIVE [Revive] (1) |
| 2 | `ITEM_MAX_POTION` (MAX POTION) | 45 | BILL [Bill] (8), PROFESSOR OAK [ProfessorOak] (34), PLUSPOWER [PlusPower] (3) |
| 3 | `ITEM_FULL_HEAL` (FULL HEAL) | 31 | PROFESSOR OAK [ProfessorOak] (4), FULL HEAL [FullHeal] (27) |
| 4 | `ITEM_PROTEIN` (PROTEIN) | 30 | PROFESSOR OAK [ProfessorOak] (5), SWITCH [Switch] (24), DEFENDER [Defender] (1) |
| 5 | `ITEM_MAX_REVIVE` (MAX REVIVE) | 29 | SWITCH [Switch] (6), POKéMON TRADER [PokemonTrader] (15), PLUSPOWER [PlusPower] (2), MAX REVIVE [MaxRevive] (6) |
| 6 | `ITEM_POTION` (POTION) | 28 | POTION [Potion] (28) |
| 7 | `ITEM_CARBOS` (CARBOS) | 27 | BILL [Bill] (1), POKéMON TRADER [PokemonTrader] (13), GUST OF WIND [GustOfWind] (9), DEFENDER [Defender] (2), REVIVE [Revive] (2) |
| 8 | `ITEM_HP_UP` (HP UP) | 27 | GUST OF WIND [GustOfWind] (14), BILL'S TELEPORTER [BillsTeleporter] (13) |
| 9 | `ITEM_ETHER` (ETHER) | 26 | BILL'S TELEPORTER [BillsTeleporter] (7), ITEM FINDER [ItemFinder] (19) |
| 10 | `ITEM_HYPER_POTION` (HYPER POTION) | 26 | BILL'S TELEPORTER [BillsTeleporter] (6), SCOOP UP [ScoopUp] (20) |
| 11 | `ITEM_CALCIUM` (CALCIUM) | 25 | SCOOP UP [ScoopUp] (5), THE BOSS'S WAY [TheBosssWay] (20) |
| 12 | `ITEM_SUPER_POTION` (SUPER POTION) | 25 | THE BOSS'S WAY [TheBosssWay] (4), SUPER POTION [SuperPotion] (21) |
| 13 | `ITEM_IRON` (IRON) | 24 | THE BOSS'S WAY [TheBosssWay] (1), POKé RECEIVER [Pokeball] (23) |
| 14 | `ITEM_PP_UP` (PP UP) | 24 | POKé RECEIVER [Pokeball] (1), POKéMON BREEDER [PokemonBreeder] (23) |
| 15 | `ITEM_ZINC` (ZINC) | 24 | POKéMON BREEDER [PokemonBreeder] (1), MASTER RECEIVER [MasterBall] (23) |
| 16 | `ITEM_FULL_RESTORE` (FULL RESTORE) | 23 | MASTER RECEIVER [MasterBall] (1), NIGHTLY GARBAGE RUN [NightlyGarbageRun] (11), POKéMON CENTER [PokemonCenter] (11) |
| 17 | `ITEM_MAX_ETHER` (MAX ETHER) | 21 | NIGHTLY GARBAGE RUN [NightlyGarbageRun] (12), COMPUTER SEARCH [ComputerSearch] (9) |
| 18 | `ITEM_PARALYZE_HEAL` (PARALYZE HEAL) | 21 | GUST OF WIND [GustOfWind] (4), COMPUTER SEARCH [ComputerSearch] (12), IMPOSTER PROF OAK [ImposterProfessorOak] (3), REVIVE [Revive] (2) |
| 19 | `ITEM_ANTIDOTE` (ANTIDOTE) | 19 | IMPOSTER PROF OAK [ImposterProfessorOak] (10), MOONLIGHT [MoonStone] (9) |
| 20 | `ITEM_ELIXIR` (ELIXIR) | 19 | MOONLIGHT [MoonStone] (5), GAMBLER [Gambler] (13), LASS [Lass] (1) |
| 21 | `ITEM_AWAKENING` (AWAKENING) | 14 | LASS [Lass] (11), MYSTERIOUS FOSSIL [MysteriousFossil] (3) |
| 22 | `ITEM_X_DEFENSE` (X DEFENSE) | 13 | DEFENDER [Defender] (13) |
| 23 | `ITEM_X_ATTACK` (X ATTACK) | 12 | DEFENDER [Defender] (1), PLUSPOWER [PlusPower] (7), IMPOSTER PROF OAK [ImposterProfessorOak] (4) |
| 24 | `ITEM_ICE_HEAL` (ICE HEAL) | 11 | MYSTERIOUS FOSSIL [MysteriousFossil] (8), MR. FUJI [MrFuji] (3) |
| 25 | `ITEM_KINGS_ROCK` (KING'S ROCK) | 11 | MR. FUJI [MrFuji] (2), FOSSIL EXCAVATION [FossilExcavation] (9) |
| 26 | `ITEM_X_SPEED` (X SPEED) | 10 | BILL [Bill] (3), POKéMON TRADER [PokemonTrader] (1), PLUSPOWER [PlusPower] (2), IMPOSTER PROF OAK [ImposterProfessorOak] (1), REVIVE [Revive] (3) |
| 27 | `ITEM_DIRE_HIT` (DIRE HIT) | 9 | PROFESSOR OAK [ProfessorOak] (2), PLUSPOWER [PlusPower] (5), REVIVE [Revive] (1), MAX REVIVE [MaxRevive] (1) |
| 28 | `ITEM_GUARD_SPEC` (GUARD SPEC.) | 9 | BILL [Bill] (3), SWITCH [Switch] (1), GUST OF WIND [GustOfWind] (1), DEFENDER [Defender] (3), IMPOSTER PROF OAK [ImposterProfessorOak] (1) |
| 29 | `ITEM_LEFTOVERS` (LEFTOVERS) | 9 | MR. FUJI [MrFuji] (5), IMAKUNI? [ImakuniCard] (4) |
| 30 | `ITEM_MENTAL_HERB` (MENTAL HERB) | 9 | BILL [Bill] (1), DEFENDER [Defender] (1), IMAKUNI? [ImakuniCard] (3), POKéMON FLUTE [PokemonFlute] (4) |
| 31 | `ITEM_WHITE_HERB` (WHITE HERB) | 9 | POKéMON FLUTE [PokemonFlute] (5), COMPUTER ERROR [ComputerError] (4) |
| 32 | `ITEM_BURN_HEAL` (BURN HEAL) | 8 | COMPUTER ERROR [ComputerError] (5), SLEEP! [Sleep] (3) |
| 33 | `ITEM_PP_MAX` (PP MAX) | 8 | IMPOSTER REVENGE [ImposterOaksRevenge] (8) |
| 34 | `ITEM_QUICK_CLAW` (QUICK CLAW) | 8 | DIGGER [Digger] (8) |
| 35 | `ITEM_BRIGHT_POWDER` (BRIGHT POWDER) | 7 | GOOP GAS ATTACK [GoopGasAttack] (7) |
| 36 | `ITEM_CHOICE_BAND` (CHOICE BAND) | 7 | POKéMON RETRANSFER [PokemonRecall] (7) |
| 37 | `ITEM_FOCUS_BAND` (FOCUS BAND) | 7 | THE ROCKET'S TRAP [TheRocketsTrap] (7) |
| 38 | `ITEM_HEAL_POWDER` (HEAL POWDER) | 7 | CLEFAIRY DOLL [ClefairyDoll] (7) |
| 39 | `ITEM_MAX_ELIXIR` (MAX ELIXIR) | 7 | SUPER SCOOP UP [SuperScoopUp] (7) |
| 40 | `ITEM_X_SP_ATK` (X SP. ATK) | 7 | POKéDEX [Pokedex] (6), RECYCLE [Recycle] (1) |
| 41 | `ITEM_SCOPE_LENS` (SCOPE LENS) | 6 | RECYCLE [Recycle] (5), ENERGY REMOVAL [EnergyRemoval] (1) |
| 42 | `ITEM_SODA_POP` (SODA POP) | 6 | ENERGY REMOVAL [EnergyRemoval] (5), DEVOLUTION SPRAY [DevolutionSpray] (1) |
| 43 | `ITEM_X_ACCURACY` (X ACCURACY) | 6 | DEVOLUTION SPRAY [DevolutionSpray] (4), CHALLENGE! [Challenge] (2) |
| 44 | `ITEM_MACHO_BRACE` (MACHO BRACE) | 5 | CHALLENGE! [Challenge] (3), SUPER ENERGY REM. [SuperEnergyRemoval] (2) |
| 45 | `ITEM_NEVER_MELT_ICE` (NEVER-MELT ICE) | 5 | SLEEP! [Sleep] (5) |
| 46 | `ITEM_ENERGY_POWDER` (ENERGY POWDER) | 4 | SUPER ENERGY REM. [SuperEnergyRemoval] (2), BILL'S PC [BillsComputer] (2) |
| 47 | `ITEM_ENERGY_ROOT` (ENERGY ROOT) | 4 | BILL'S PC [BillsComputer] (2), MAINTENANCE [Maintenance] (2) |
| 48 | `ITEM_EXP_SHARE_SMALL` (EXP. SHARE S) | 4 | MAINTENANCE [Maintenance] (2), ROCKET SNEAK ATK [RocketsSneakAttack] (2) |
| 49 | `ITEM_LEMONADE` (LEMONADE) | 4 | ROCKET SNEAK ATK [RocketsSneakAttack] (2), TEAM ROCKET! [HereComesTeamRocket] (2) |
| 50 | `ITEM_REVIVAL_HERB` (REVIVAL HERB) | 4 | POTION [Potion] (2), TEAM ROCKET! [HereComesTeamRocket] (2) |

**Total:** 778 ubicaciones reemplazadas en 50 items no-TCG.

## Comprobación de items no permitidos

- Items reemplazados fuera del ranking filtrado permitido: **0** (ninguno)
- Items excluidos (sin efecto, berries, Poké Balls, TMs/HMs, Key Items, Rare Candy, Fluffy Tail, Exp. Candy L y piedras evolutivas): **0 ubicaciones reemplazadas**.
- `King's Rock`: **11 ubicaciones** reemplazadas (sigue permitido).
- `Oval Stone`: **0 ubicaciones** reemplazadas (permitido, pero fuera del top 50).

## Ranking de cartas TCG por apariciones en decks (y emparejamiento con el ranking no-TCG)

Las 50 cartas Trainer/Supporter del catálogo (IDs 382-431) están ordenadas por **apariciones en decks**: número de decks (de los 121 mazos vanilla de `poketcg2-en/src/data/decks.asm`) en los que aparece la carta; desempate por copias totales y después por ID de carta. El ranking no-TCG filtrado se empareja puesto a puesto con este ranking TCG (el puesto 1 no-TCG recibe el conteo de la carta TCG del puesto 1, etc.). No hay más de 50 cartas Trainer/Supporter en el catálogo: las 50 están incluidas. El label interno `Pokeball` (ID 426) es la carta **`POKé RECEIVER`** (puesto 13); `MasterBall` (ID 423) es `MASTER RECEIVER` (puesto 15); `BillsComputer` (422) es `BILL'S PC` (puesto 47).

| Puesto | Apariciones no-TCG | Carta TCG (label) | ID | Nombre visible | Decks (de 121) | Copias |
|---:|---:|---|---:|---|---:|---:|
| 1 | 54 | Bill | 420 | BILL | 108 | 296 |
| 2 | 45 | ProfessorOak | 385 | PROFESSOR OAK | 84 | 115 |
| 3 | 31 | Switch | 410 | SWITCH | 58 | 123 |
| 4 | 30 | Potion | 387 | POTION | 46 | 112 |
| 5 | 29 | PokemonTrader | 412 | POKéMON TRADER | 32 | 71 |
| 6 | 28 | GustOfWind | 398 | GUST OF WIND | 31 | 72 |
| 7 | 27 | FullHeal | 400 | FULL HEAL | 31 | 56 |
| 8 | 27 | Defender | 397 | DEFENDER | 24 | 64 |
| 9 | 26 | PlusPower | 409 | PLUSPOWER | 21 | 49 |
| 10 | 26 | BillsTeleporter | 421 | BILL'S TELEPORTER | 16 | 44 |
| 11 | 25 | ScoopUp | 411 | SCOOP UP | 16 | 37 |
| 12 | 25 | TheBosssWay | 418 | THE BOSS'S WAY | 15 | 32 |
| 13 | 24 | Pokeball | 426 | POKé RECEIVER | 14 | 30 |
| 14 | 24 | PokemonBreeder | 416 | POKéMON BREEDER | 14 | 27 |
| 15 | 24 | MasterBall | 423 | MASTER RECEIVER | 13 | 23 |
| 16 | 23 | NightlyGarbageRun | 427 | NIGHTLY GARBAGE RUN | 12 | 26 |
| 17 | 21 | ComputerSearch | 405 | COMPUTER SEARCH | 11 | 20 |
| 18 | 21 | SuperPotion | 382 | SUPER POTION | 8 | 13 |
| 19 | 19 | ImposterProfessorOak | 402 | IMPOSTER PROF OAK | 8 | 12 |
| 20 | 19 | ItemFinder | 393 | ITEM FINDER | 7 | 13 |
| 21 | 14 | MoonStone | 396 | MOONLIGHT | 6 | 13 |
| 22 | 13 | Gambler | 388 | GAMBLER | 6 | 6 |
| 23 | 12 | Lass | 424 | LASS | 5 | 6 |
| 24 | 11 | PokemonCenter | 415 | POKéMON CENTER | 4 | 7 |
| 25 | 11 | MysteriousFossil | 399 | MYSTERIOUS FOSSIL | 3 | 12 |
| 26 | 10 | MrFuji | 408 | MR. FUJI | 3 | 10 |
| 27 | 9 | ImakuniCard | 383 | IMAKUNI? | 3 | 8 |
| 28 | 9 | PokemonFlute | 417 | POKéMON FLUTE | 3 | 8 |
| 29 | 9 | ComputerError | 404 | COMPUTER ERROR | 3 | 5 |
| 30 | 9 | Revive | 389 | REVIVE | 3 | 4 |
| 31 | 9 | FossilExcavation | 386 | FOSSIL EXCAVATION | 2 | 6 |
| 32 | 8 | Sleep | 403 | SLEEP! | 2 | 6 |
| 33 | 8 | ImposterOaksRevenge | 401 | IMPOSTER REVENGE | 2 | 4 |
| 34 | 8 | Digger | 406 | DIGGER | 2 | 4 |
| 35 | 7 | GoopGasAttack | 419 | GOOP GAS ATTACK | 2 | 4 |
| 36 | 7 | PokemonRecall | 413 | POKéMON RETRANSFER | 2 | 3 |
| 37 | 7 | TheRocketsTrap | 431 | THE ROCKET'S TRAP | 2 | 3 |
| 38 | 7 | ClefairyDoll | 407 | CLEFAIRY DOLL | 1 | 4 |
| 39 | 7 | SuperScoopUp | 391 | SUPER SCOOP UP | 1 | 2 |
| 40 | 7 | MaxRevive | 390 | MAX REVIVE | 1 | 1 |
| 41 | 6 | Pokedex | 414 | POKéDEX | 1 | 1 |
| 42 | 6 | Recycle | 428 | RECYCLE | 1 | 1 |
| 43 | 6 | EnergyRemoval | 384 | ENERGY REMOVAL | 0 | 0 |
| 44 | 5 | DevolutionSpray | 392 | DEVOLUTION SPRAY | 0 | 0 |
| 45 | 5 | Challenge | 394 | CHALLENGE! | 0 | 0 |
| 46 | 4 | SuperEnergyRemoval | 395 | SUPER ENERGY REM. | 0 | 0 |
| 47 | 4 | BillsComputer | 422 | BILL'S PC | 0 | 0 |
| 48 | 4 | Maintenance | 425 | MAINTENANCE | 0 | 0 |
| 49 | 4 | RocketsSneakAttack | 429 | ROCKET SNEAK ATK | 0 | 0 |
| 50 | 4 | HereComesTeamRocket | 430 | TEAM ROCKET! | 0 | 0 |

## Asignación de item canónico por carta (1:1)

Cada una de las 50 cartas Trainer/Supporter tiene un único item canónico distinto (`equivItemId`). Ningún item excluido se usa como canónico ni como icono.

| Carta TCG (label interno) | ID | Nombre visible | Ubicaciones | Item canónico |
|---|---:|---|---:|---|
| SuperPotion | 382 | SUPER POTION | 21 | `ITEM_SUPER_POTION` |
| ImakuniCard | 383 | IMAKUNI? | 9 | `ITEM_SCOPE_LENS` |
| EnergyRemoval | 384 | ENERGY REMOVAL | 6 | `ITEM_QUICK_CLAW` |
| ProfessorOak | 385 | PROFESSOR OAK | 45 | `ITEM_PROTEIN` |
| FossilExcavation | 386 | FOSSIL EXCAVATION | 9 | `ITEM_KINGS_ROCK` |
| Potion | 387 | POTION | 30 | `ITEM_POTION` |
| Gambler | 388 | GAMBLER | 13 | `ITEM_LEMONADE` |
| Revive | 389 | REVIVE | 9 | `ITEM_REVIVE` |
| MaxRevive | 390 | MAX REVIVE | 7 | `ITEM_MAX_REVIVE` |
| SuperScoopUp | 391 | SUPER SCOOP UP | 7 | `ITEM_WHITE_HERB` |
| DevolutionSpray | 392 | DEVOLUTION SPRAY | 5 | `ITEM_BRIGHT_POWDER` |
| ItemFinder | 393 | ITEM FINDER | 19 | `ITEM_PARALYZE_HEAL` |
| Challenge | 394 | CHALLENGE! | 5 | `ITEM_CHOICE_BAND` |
| SuperEnergyRemoval | 395 | SUPER ENERGY REM. | 4 | `ITEM_FOCUS_BAND` |
| MoonStone | 396 | MOONLIGHT | 14 | `ITEM_ENERGY_POWDER` |
| Defender | 397 | DEFENDER | 27 | `ITEM_X_DEFENSE` |
| GustOfWind | 398 | GUST OF WIND | 28 | `ITEM_ETHER` |
| MysteriousFossil | 399 | MYSTERIOUS FOSSIL | 11 | `ITEM_ELIXIR` |
| FullHeal | 400 | FULL HEAL | 27 | `ITEM_FULL_HEAL` |
| ImposterOaksRevenge | 401 | IMPOSTER REVENGE | 8 | `ITEM_X_SPEED` |
| ImposterProfessorOak | 402 | IMPOSTER PROF OAK | 19 | `ITEM_MAX_ETHER` |
| Sleep | 403 | SLEEP! | 8 | `ITEM_NEVER_MELT_ICE` |
| ComputerError | 404 | COMPUTER ERROR | 9 | `ITEM_ICE_HEAL` |
| ComputerSearch | 405 | COMPUTER SEARCH | 21 | `ITEM_ZINC` |
| Digger | 406 | DIGGER | 8 | `ITEM_DIRE_HIT` |
| ClefairyDoll | 407 | CLEFAIRY DOLL | 7 | `ITEM_MACHO_BRACE` |
| MrFuji | 408 | MR. FUJI | 10 | `ITEM_AWAKENING` |
| PlusPower | 409 | PLUSPOWER | 26 | `ITEM_X_ATTACK` |
| Switch | 410 | SWITCH | 31 | `ITEM_CARBOS` |
| ScoopUp | 411 | SCOOP UP | 25 | `ITEM_CALCIUM` |
| PokemonTrader | 412 | POKéMON TRADER | 29 | `ITEM_HP_UP` |
| PokemonRecall | 413 | POKéMON RETRANSFER | 7 | `ITEM_LEFTOVERS` |
| Pokedex | 414 | POKéDEX | 6 | `ITEM_BURN_HEAL` |
| PokemonCenter | 415 | POKéMON CENTER | 11 | `ITEM_FULL_RESTORE` |
| PokemonBreeder | 416 | POKéMON BREEDER | 24 | `ITEM_REVIVAL_HERB` |
| PokemonFlute | 417 | POKéMON FLUTE | 9 | `ITEM_SODA_POP` |
| TheBosssWay | 418 | THE BOSS'S WAY | 25 | `ITEM_ENERGY_ROOT` |
| GoopGasAttack | 419 | GOOP GAS ATTACK | 7 | `ITEM_GUARD_SPEC` |
| Bill | 420 | BILL | 54 | `ITEM_MAX_POTION` |
| BillsTeleporter | 421 | BILL'S TELEPORTER | 26 | `ITEM_HYPER_POTION` |
| BillsComputer | 422 | BILL'S PC | 4 | `ITEM_HEAL_POWDER` |
| MasterBall | 423 | MASTER RECEIVER | 24 | `ITEM_EXP_SHARE_SMALL` |
| Lass | 424 | LASS | 12 | `ITEM_ANTIDOTE` |
| Maintenance | 425 | MAINTENANCE | 4 | `ITEM_MAX_ELIXIR` |
| Pokeball | 426 | POKé RECEIVER | 24 | `ITEM_IRON` |
| NightlyGarbageRun | 427 | NIGHTLY GARBAGE RUN | 23 | `ITEM_PP_UP` |
| Recycle | 428 | RECYCLE | 6 | `ITEM_PP_MAX` |
| RocketsSneakAttack | 429 | ROCKET SNEAK ATK | 4 | `ITEM_X_ACCURACY` |
| HereComesTeamRocket | 430 | TEAM ROCKET! | 4 | `ITEM_X_SP_ATK` |
| TheRocketsTrap | 431 | THE ROCKET'S TRAP | 7 | `ITEM_MENTAL_HERB` |

## Iconos: donación de items excluidos

- Se revisó que ninguna carta TCG use como `equivItemId` ni como `iconItemId` un item excluido.
- Cambios realizados para eliminar donaciones detectadas en cartas:
  - `ITEM_MOON_STONE` (carta Moon Stone, 396) usaba `ITEM_MOON_STONE` como icono → ahora usa `ITEM_STAR_SWEET` (estrella brillante, objeto no obtenible en HNS).
  - `ITEM_RARE_CANDY` (carta Pokémon Breeder, 416) usaba `ITEM_RARE_CANDY` como icono → ahora usa `ITEM_SOOTHE_BELL`.
  - `ITEM_EXP_CANDY_L` no es usado como icono por ninguna carta.
- Verificación final: 0 referencias de `equivItemId` o `iconItemId` de las 50 cartas a items excluidos.
- El objeto existente `ITEM_INFINITE_RARE_CANDIES` (RARECANDY BOX) conserva su icono original de Rare Candy; no se modificó.
- `Devolution Spray` mantiene el icono de `ITEM_EVERSTONE`, que no forma parte de la lista de irremplazables (no es una piedra evolutiva usable; es un objeto de retención).

## Duplicados en una misma ubicación

- Las 34 tiendas mapeadas tienen listas de cartas sin duplicados (cada carta aparece una sola vez por tienda).
- Se corrigieron 3 duplicados de carta dentro de una misma ubicación cuyo(s) item(s) original(es) no estaban duplicados:
  - `['trainer_hill', '0', '9']`: `Bill` -> intercambio de objetivo entre `src/trainer_hill.c:sPrizeListEarthQuake` y `data/maps/DarkCave_NorthSide_hns/scripts.inc bg FLAG_HIDDEN_ITEM_DARKCAVE_NORTHSIDE_REVIVE`.
  - `['exchange', 'BattleFrontier_ExchangeServiceCorner']`: `ImakuniCard` -> intercambio de objetivo entre `data/maps/BattleFrontier_ExchangeServiceCorner/scripts.inc:315 setitemandprice BattleFrontier_ExchangeServiceCorner_EventScript_MentalHerb` y `data/maps/Route120/scripts.inc bg FLAG_HIDDEN_ITEM_ROUTE_120_REVIVE`.
  - `['table', 'arena_long']`: `ImakuniCard` -> intercambio de objetivo entre `src/battle_arena.c:sLongStreakPrizeItems` y `data/maps/AbandonedShip_Rooms2_1F/scripts.inc object FLAG_ITEM_ABANDONED_SHIP_ROOMS_2_1F_REVIVE`.
- Los únicos duplicados restantes por diseño están en la tabla de preguntas de Lilycove (cuando los items originales de esas mismas posiciones ya estaban duplicados).

## Más allá del top 50

- En el catálogo TCG del juego existen exactamente 50 cartas de item/supporter (IDs 382-431): 34 `CARD_TYPE_TRAINER_ITEM`, 14 `CARD_TYPE_TRAINER_SUPPORTER` y 2 cartas que en TCG son Trainer Item pero el motor modela como Pokémon Básico (`Mysterious Fossil` y `Clefairy Doll`). Las 50 están incluidas en el mapeo 1:1; no hay más cartas Trainer/Supporter existentes sin asignar.
- El resto del catálogo (673 cartas) son cartas Pokémon, no items/supporters.
- Del ranking no-TCG filtrado quedan **136 items** fuera del top 50: sus ubicaciones no se reemplazan y conservan el item ordinario en modo no-TCG (y en TCG quedan como items ordinarios, igual que los items excluidos sin equivalente).
  - `ITEM_SILK_SCARF` (4 apariciones)
  - `ITEM_BLUE_FLUTE` (3 apariciones)
  - `ITEM_CHARCOAL` (3 apariciones)
  - `ITEM_CHOICE_SPECS` (3 apariciones)
  - `ITEM_DEEP_SEA_SCALE` (3 apariciones)
  - `ITEM_DEEP_SEA_TOOTH` (3 apariciones)
  - `ITEM_EVERSTONE` (3 apariciones)
  - `ITEM_EXPERT_BELT` (3 apariciones)
  - `ITEM_FRESH_WATER` (3 apariciones)
  - `ITEM_HARD_STONE` (3 apariciones)
  - `ITEM_LAVA_COOKIE` (3 apariciones)
  - `ITEM_LAX_INCENSE` (3 apariciones)
  - `ITEM_LIFE_ORB` (3 apariciones)
  - `ITEM_LUCKY_EGG` (3 apariciones)
  - `ITEM_MAGNET` (3 apariciones)
  - `ITEM_RAGE_CANDY_BAR` (3 apariciones)
  - `ITEM_RED_FLUTE` (3 apariciones)
  - `ITEM_SEA_INCENSE` (3 apariciones)
  - `ITEM_SHARP_BEAK` (3 apariciones)
  - `ITEM_SHELL_BELL` (3 apariciones)
  - `ITEM_SMOKE_BALL` (3 apariciones)
  - `ITEM_WISE_GLASSES` (3 apariciones)
  - `ITEM_YELLOW_FLUTE` (3 apariciones)
  - `ITEM_ZOOM_LENS` (3 apariciones)
  - `ITEM_ABILITY_CAPSULE` (2 apariciones)
  - `ITEM_ABILITY_PATCH` (2 apariciones)
  - `ITEM_AIR_BALLOON` (2 apariciones)
  - `ITEM_AMULET_COIN` (2 apariciones)
  - `ITEM_ASSAULT_VEST` (2 apariciones)
  - `ITEM_BLACK_GLASSES` (2 apariciones)
  - `ITEM_CHOICE_SCARF` (2 apariciones)
  - `ITEM_CLEANSE_TAG` (2 apariciones)
  - `ITEM_DRAGON_SCALE` (2 apariciones)
  - `ITEM_DUBIOUS_DISC` (2 apariciones)
  - `ITEM_EJECT_BUTTON` (2 apariciones)
  - `ITEM_ELECTIRIZER` (2 apariciones)
  - `ITEM_EVIOLITE` (2 apariciones)
  - `ITEM_FLAME_ORB` (2 apariciones)
  - `ITEM_FOCUS_SASH` (2 apariciones)
  - `ITEM_HEAVY_DUTY_BOOTS` (2 apariciones)
  - `ITEM_LUCKY_PUNCH` (2 apariciones)
  - `ITEM_METAL_COAT` (2 apariciones)
  - `ITEM_METRONOME` (2 apariciones)
  - `ITEM_MIRACLE_SEED` (2 apariciones)
  - `ITEM_MODEST_MINT` (2 apariciones)
  - `ITEM_MOOMOO_MILK` (2 apariciones)
  - `ITEM_MUSCLE_BAND` (2 apariciones)
  - `ITEM_OVAL_STONE` (2 apariciones)
  - `ITEM_POKE_DOLL` (2 apariciones)
  - `ITEM_POWER_ANKLET` (2 apariciones)
  - `ITEM_POWER_BAND` (2 apariciones)
  - `ITEM_POWER_BELT` (2 apariciones)
  - `ITEM_POWER_BRACER` (2 apariciones)
  - `ITEM_POWER_LENS` (2 apariciones)
  - `ITEM_POWER_WEIGHT` (2 apariciones)
  - `ITEM_PROTECTOR` (2 apariciones)
  - `ITEM_REAPER_CLOTH` (2 apariciones)
  - `ITEM_RED_CARD` (2 apariciones)
  - `ITEM_ROCKY_HELMET` (2 apariciones)
  - `ITEM_SACRED_ASH` (2 apariciones)
  - `ITEM_SOFT_SAND` (2 apariciones)
  - `ITEM_SOOTHE_BELL` (2 apariciones)
  - `ITEM_SPELL_TAG` (2 apariciones)
  - `ITEM_TOXIC_ORB` (2 apariciones)
  - `ITEM_UPGRADE` (2 apariciones)
  - `ITEM_WAVE_INCENSE` (2 apariciones)
  - `ITEM_WEAKNESS_POLICY` (2 apariciones)
  - `ITEM_WIDE_LENS` (2 apariciones)
  - `ITEM_ADAMANT_MINT` (1 apariciones)
  - `ITEM_ADRENALINE_ORB` (1 apariciones)
  - `ITEM_BERRY_JUICE` (1 apariciones)
  - `ITEM_BIG_MALASADA` (1 apariciones)
  - `ITEM_BIG_ROOT` (1 apariciones)
  - `ITEM_BLACK_AUGURITE` (1 apariciones)
  - `ITEM_BLACK_BELT` (1 apariciones)
  - `ITEM_BLACK_SLUDGE` (1 apariciones)
  - `ITEM_BOLD_MINT` (1 apariciones)
  - `ITEM_BRAVE_MINT` (1 apariciones)
  - `ITEM_CALM_MINT` (1 apariciones)
  - `ITEM_CAREFUL_MINT` (1 apariciones)
  - `ITEM_DESTINY_KNOT` (1 apariciones)
  - `ITEM_DRACO_PLATE` (1 apariciones)
  - `ITEM_DRAGON_FANG` (1 apariciones)
  - `ITEM_DREAD_PLATE` (1 apariciones)
  - `ITEM_EARTH_PLATE` (1 apariciones)
  - `ITEM_FAIRY_GEM` (1 apariciones)
  - `ITEM_FIST_PLATE` (1 apariciones)
  - `ITEM_FLAME_PLATE` (1 apariciones)
  - `ITEM_FULL_INCENSE` (1 apariciones)
  - `ITEM_GALARICA_CUFF` (1 apariciones)
  - `ITEM_GALARICA_WREATH` (1 apariciones)
  - `ITEM_GENTLE_MINT` (1 apariciones)
  - `ITEM_GRIP_CLAW` (1 apariciones)
  - `ITEM_HASTY_MINT` (1 apariciones)
  - `ITEM_ICICLE_PLATE` (1 apariciones)
  - `ITEM_ICY_ROCK` (1 apariciones)
  - `ITEM_IMPISH_MINT` (1 apariciones)
  - `ITEM_INSECT_PLATE` (1 apariciones)
  - `ITEM_IRON_BALL` (1 apariciones)
  - `ITEM_IRON_PLATE` (1 apariciones)
  - `ITEM_JOLLY_MINT` (1 apariciones)
  - `ITEM_LAGGING_TAIL` (1 apariciones)
  - `ITEM_LAX_MINT` (1 apariciones)
  - `ITEM_LEEK` (1 apariciones)
  - `ITEM_LIGHT_CLAY` (1 apariciones)
  - `ITEM_LONELY_MINT` (1 apariciones)
  - `ITEM_MAGMARIZER` (1 apariciones)
  - `ITEM_MEADOW_PLATE` (1 apariciones)
  - `ITEM_MILD_MINT` (1 apariciones)
  - `ITEM_MIND_PLATE` (1 apariciones)
  - `ITEM_MIRROR_HERB` (1 apariciones)
  - `ITEM_MYSTIC_WATER` (1 apariciones)
  - `ITEM_NAIVE_MINT` (1 apariciones)
  - `ITEM_NAUGHTY_MINT` (1 apariciones)
  - `ITEM_ODD_INCENSE` (1 apariciones)
  - `ITEM_PEAT_BLOCK` (1 apariciones)
  - `ITEM_PIXIE_PLATE` (1 apariciones)
  - `ITEM_POISON_BARB` (1 apariciones)
  - `ITEM_PURE_INCENSE` (1 apariciones)
  - `ITEM_QUIET_MINT` (1 apariciones)
  - `ITEM_RASH_MINT` (1 apariciones)
  - `ITEM_RAZOR_CLAW` (1 apariciones)
  - `ITEM_RAZOR_FANG` (1 apariciones)
  - `ITEM_RELAXED_MINT` (1 apariciones)
  - `ITEM_ROSE_INCENSE` (1 apariciones)
  - `ITEM_SASSY_MINT` (1 apariciones)
  - `ITEM_SERIOUS_MINT` (1 apariciones)
  - `ITEM_SKY_PLATE` (1 apariciones)
  - `ITEM_SNOWBALL` (1 apariciones)
  - `ITEM_SOUL_DEW` (1 apariciones)
  - `ITEM_SPLASH_PLATE` (1 apariciones)
  - `ITEM_SPOOKY_PLATE` (1 apariciones)
  - `ITEM_STONE_PLATE` (1 apariciones)
  - `ITEM_TIMID_MINT` (1 apariciones)
  - `ITEM_TOXIC_PLATE` (1 apariciones)
  - `ITEM_ZAP_PLATE` (1 apariciones)

## Orden de los Poké Mart en TCG

- Cada tienda conserva el orden de su propia lista no-TCG: cada carta ocupa la posición relativa del objeto original que reemplaza, no la posición del ranking TCG. El orden se mantiene aunque el surtido de la tienda tenga solo un subconjunto o cambie según el progreso. Los objetos no reemplazados (Poké Balls, Repels, TMs u otros objetos reales) permanecen en la tienda como objetos normales, intercalados en su posición original junto a las cartas.
- El mismo criterio mixto aplica a las tiendas de BP y al almacenamiento de objetos de la PC del jugador.
- Inventario mixto final de las 34 tiendas: 234 casillas de carta, 127 casillas de objeto real sin reemplazar (56 objetos distintos). 26 tiendas combinan cartas y objetos reales, y 8 son solo de cartas. Todas respetan la posición original de cada casilla.
- La PC de objetos del jugador conserva nombres, iconos y descripciones de carta para los items canónicos mapeados y muestra nombres, iconos y descripciones normales para los objetos reales; al retirar, las cartas van al binder y los objetos reales a su bolsillo normal.
- Los vendedores por script que intercambian un item a la vez (bebidas de Lilycove/Goldenrod, polvo de baya de Slateport, intercambio de fragmentos de Route 124) también son mixtos: cada posición decide por runtime si entrega carta o el objeto real, y el nombre mostrado se bufferiza después de la resolución.
- La Bolsa (Bag) ya separa binder de cartas y bolsillos de objetos reales en la vista combinada de TCG; no requiere un mapeo adicional.

## Evaluación final

- Ranking no-TCG vs TCG: **idéntico número a número** (total 778 en ambos).
- Las 50 cartas tienen destinos propios y aparecen en más de un mapa/fuente.
- Distribución por categoría: `hidden 106`, `visible 215`, `prize 130`, `mart 304`, `npc 22`, `start 1`.
- Documento y tablas C (`src/tcg_item_sources.c`, `include/tcg_item_sources.h`) generados desde el mismo manifiesto; auditoría automática en `test/tcg_host/run_tests.py`.
