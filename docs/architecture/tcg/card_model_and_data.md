# Modelo de carta y pipeline de datos

## `struct TcgCardInfo`

Definido en `include/tcg.h`. Campos principales:

- `cardId`, `setId`, `cardNumber`, `name`, `description`
- `cardType`: `BASIC`, `STAGE1`, `STAGE2`, `TRAINER_ITEM`,
  `TRAINER_SUPPORTER`
- `species`, `maxHp`, `energyType`, `weaknessType`, `resistanceType`,
  `retreatCost`
- `moves[]` (nombre, coste, daño, efecto, texto)
- metadatos de desafíos/recompensas/iconos/paleta

La tabla `gTcgCards[NUM_TCG_CARDS + 1]` se genera en `src/data/tcg_cards.h`.
No editar a mano: modificar fuentes/manifiestos y regenerar con los scripts.

## Generadores y validadores

| Herramienta | Función |
|---|---|
| `tools/generate_tcg_data.py` | Genera `src/data/tcg_cards.h`, `include/constants/tcg_cards.h`, `tcg_decks.h`, `trainer_tcg_decks.h`. |
| `tools/update_moves_and_items.py` | Actualiza `src/data/moves_info.h`, `items.h` y reportes; debe preservar entradas HnS. |
| `tools/generate_hns_tcg_decks.py` | Genera `src/data/trainer_tcg_decks_hns.h`. |
| `tools/generate_trainer_variant_decks.py` | Genera mazos variantes/mapeos. |
| `tools/generate_tcg_item_sources.py` | Genera fuentes de obtención TCG y manifiesto. |
| `tools/generate_tcg_item_palettes.py` | Genera paletas de items TCG. |
| `tools/audit_tcg_data.py` | Audita consistencia del catálogo. |
| `tools/validate_all_decks.py` | Valida mazos. |

Los manifiestos relevantes incluyen `tools/tcg_move_metadata.json`,
`tools/tcg_item_sources_manifest.json` y reportes de texto en `tools/*.txt`.

## Convenciones

- Las constantes de cartas viven en `include/constants/tcg_cards.h` (generado).
- Los IDs de carta son `u16`; `0`/inválido debe tratarse como carta vacía.
- Las reglas deben consultar `GetTcgCardInfo(cardId)` y no duplicar tablas de
  cartas en UI.
- Los textos de movimiento/descripción se envuelven con
  `TcgCard_GetDescriptionText` / `TcgFormatCardText`; el ajuste de fuente y
  líneas debe hacerse en el modelo de presentación compartido, no por pantalla.
- Cualquier nuevo efecto de ataque debe tener datos en el manifiesto y una
  prueba en el harness de reglas.
