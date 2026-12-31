# CardView compartido

## Estado actual y objetivo

Actualmente el card viewer está implementado dos veces:

- batalla: `src/tcg_battle_ui.c` (`TcgUi_DrawCard*`, `TcgUi_DrawCardMoveInfoWindow`,
  `TcgUi_DrawCardHints`, `TcgUi_FinishCardRaiseLayout`),
- mano: `src/party_menu.c` (`TcgNewHand_DrawCard*`, `TcgNewHand_ShowMoveInfo`,
  `TcgNewHand_FinishCardRaiseLayout`).

Comparten únicamente:

- modelo de filas/descripciones: `TcgBattleUi_BuildCardRowsForCard`,
  `TcgBattleUi_GetCardRowDescriptionForCard`,
- paleta: `TcgBattleUi_LoadCardViewerPaletteForCard`,
- transición de subida/bajada: `TcgCardRaise_State` (`TcgCardRaise_*`).

La UI de cartas debe centralizarse en un componente `CardView` independiente de
batalla y de la mano. Las pantallas futuras (Deck Builder, Colección/Álbum,
Tienda/Sobres, Cementerio/Descarte, Vista previa) deben instanciar el mismo
componente.

## API pública objetivo

### Configuración y estado

```c
enum TcgCardViewVariant
{
    TCG_CARD_VIEW_FULL,       // carta completa (batalla, mano, colección, preview)
    TCG_CARD_VIEW_COMPACT,    // carta reducida (deck builder, listas)
    TCG_CARD_VIEW_SLOT,       // icono + código + tipo (mano/bench/deck)
    TCG_CARD_VIEW_MINI,       // miniatura (álbum, tienda)
    TCG_CARD_VIEW_BACK,       // reverso
};

enum TcgCardViewFlag
{
    TCG_CARD_VIEW_FACE_UP        = 1u << 0,
    TCG_CARD_VIEW_HOVERED        = 1u << 1,
    TCG_CARD_VIEW_SELECTED       = 1u << 2,
    TCG_CARD_VIEW_TAPPED         = 1u << 3,
    TCG_CARD_VIEW_DAMAGED        = 1u << 4,
    TCG_CARD_VIEW_DISABLED       = 1u << 5,
    TCG_CARD_VIEW_DIM_BACKGROUND = 1u << 6,
    TCG_CARD_VIEW_SHOW_MOVE_INFO = 1u << 7,
};

struct TcgCardViewConfig
{
    u8 variant;
    s16 x, y;
    u8 priority;
    u8 maxActions;
    u8 actionMode;
};

struct TcgCardViewState
{
    u16 cardId;
    u8 flags;
    u8 focusKind;
    u8 focusedAction;
    u8 focusedMove;
    u8 moveInfoRow;
    u8 enabledActionMask;
    u16 damage;
    u16 remainingHp;
    u8 attachedEnergy[TCG_NUM_ENERGY_TYPES];
    u8 specialCondition;
};

struct TcgCardView;

struct TcgCardView *TcgCardView_Create(const struct TcgCardViewConfig *config);
void TcgCardView_Destroy(struct TcgCardView *view);
void TcgCardView_SetConfig(struct TcgCardView *view, const struct TcgCardViewConfig *config);
void TcgCardView_SetCard(struct TcgCardView *view, u16 cardId);
void TcgCardView_SetVariant(struct TcgCardView *view, u8 variant);
void TcgCardView_SetState(struct TcgCardView *view, const struct TcgCardViewState *state);
void TcgCardView_SetActions(struct TcgCardView *view,
                            const struct TcgCardViewAction *actions, u8 count);
void TcgCardView_SetMoveInfo(struct TcgCardView *view, u8 row);
```

### Animaciones

- `TcgCardView_SlideIn` / `SlideOut` (slide vertical de pantalla completa)
- `TcgCardView_StartRaise(up)` (Move Info raise/lower de 8 px)
- `TcgCardView_PlaySelect` (hover/selección)
- `TcgCardView_PlayDamage` (flash/daño)
- `TcgCardView_PlayEnergyAttach(type)` (energía)
- `TcgCardView_IsAnimating`

Las animaciones no cambian reglas: sólo reproducen estado visual y notifican
finalización al presentador mediante callback. La transición de raise debe
usar el estado compartido `TcgCardRaise_*`.

### Contrato de render

1. El presentador llama a `TcgCardView_Draw(view)` tras actualizar el estado.
2. La vista escribe tiles de ventana y tilemap en WRAM, y marca tilemap
   pendiente.
3. En el callback principal, **después de `BuildOamBuffer`**, se llama al
   `FlushTilemap` compartido (`TcgCardRaise_FlushTilemap` / equivalente único).
4. En VBlank se resuelve el scroll BG0 (`TcgCardRaise_ResolveVOFS`) y el clip
   `WIN0` desde el estado comprometido.
5. Ninguna vista debe llamar directamente `SetGpuReg(REG_OFFSET_BG0VOFS)`.

### Reglas de separación

- `CardView` no decide acciones legales ni consume `gTcgBattleState`.
- Las acciones (`Send Out`, `View`, `Play`, `Attach`, `Retreat`) se pasan como
  `struct TcgCardViewAction { label, id, enabled, selected }`.
- Las pantallas deciden qué acciones mostrar; `CardView` sólo las dibuja y
  reporta selección/confirmación.
- Los datos de carta/descripción/paleta se obtienen del modelo de presentación
  compartido, no de `tcg_battle_ui`.

## Variantes y usos previstos

| Variante | Uso |
|---|---|
| `FULL` | Batalla, HandView, Colección, Vista previa |
| `COMPACT` | Deck Builder, listas de mazos, descarte |
| `SLOT` | Mano, bench, deck slots |
| `MINI` | Álbum, tienda, sobres, resultados |
| `BACK` | Reverso de carta |

## Estado de implementación actual

Extraído y compartido entre batalla y mano:

- modelo de filas/descripción: `src/tcg/ui/card_view.c`
  (`TcgCardView_BuildRows`, `TcgCardView_GetRowDescription`),
- paletas de carta y color de cuerpo (`TcgCardView_LoadPalette`,
  `TcgCardView_LoadPalettesForInfo`),
- dibujo de costes/debilidad/retirada (`TcgCardView_DrawCostWindow`,
  `TcgCardView_DrawSmallCostWindow`),
- ajuste de nombres largos (`TcgCardView_SplitCardName`),
- formateo de Move Info en dos líneas (`TcgCardView_BuildMoveInfoLines`),
- estado y transiciones de raise (`TcgCardRaise_*` en
  `src/tcg/ui/card_transition.c`),
- estado ligero de instancia (`struct TcgCardView` y setters de configuración/
  estado para futuras variantes),
- predicados/geometría compartida de filas: `TcgCardView_HasWeakness`,
  `TcgCardView_GetRetreatCost`, `TcgCardView_GetRowSlot`,
  `TcgCardView_GetRowTextY`, usados tanto por batalla como por mano para evitar
  cláusulas duplicadas de layout.

Pendiente para siguientes fases: unificar el render completo del panel/arte y
migrar los hosts de batalla y mano a una única instancia de `TcgCardView`.

## Criterios de aceptación

- No debe quedar dibujo de carta duplicado entre `tcg_battle_ui.c` y
  `party_menu.c`.
- Cambiar layout/colores/Move Info/animación de carta debe afectar a batalla y
  mano automáticamente.
- El card view debe poder renderizar una carta sin abrir batalla ni party menu
  (test de host/preview).
