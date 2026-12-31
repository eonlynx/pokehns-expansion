# Recursos y memoria

## Presupuesto observado

En el build actual `MODE_BOTH` (HnS):

- EWRAM: ~99.1 % de 256 KB.
- IWRAM: ~87.2 % de 32 KB.
- ROM: ~96.4 % de 32 MB.

Cualquier aumento de estáticos o buffers debe compensarse o justificarse; el
margen es mínimo.

## Tipos de recursos

- **Estáticos EWRAM/IWRAM**: estado de UI (`sTcgUi`, HandView, `sPartyMenuInternal`),
  estado de batalla (`gTcgBattleState`, `gTcgField`, `gTcgHand`), buffers de
  mensajes/animaciones, paletas de item TCG, bits de shiny, etc.
- **Heap (`Alloc`/`AllocZeroed`)**: buffers de ventana (`tileData`), tilemaps de
  ventanas, `sPartyMenuInternal`, `sPartyBgTilemapBuffer`, `sPartyBgGfxTilemap`,
  buffers de descompresión, arte de carta (`Alloc(0x1000)` temporal en
  `TcgCardIcon_CreateCardArtSprite`).
- **VRAM**: tiles BG/OBJ, tilemaps BG0/BG1/BG2, paletas BG/OBJ.
- **Audio**: tablas GBS TCG (`gTcgGBSSongTable`), canciones `sound/songs/tcg`.
- **ROM**: `gTcgCards` y genealogía de datos generados; assets de cartas,
  iconos, fondos, música.

## Recursos ociosos por modo

Cuando se juega TCG (en `MODE_BOTH` o `MODE_TCG_ONLY`), los recursos exclusivos
 de presentación clásica no se usan durante la sesión TCG:

- party menu clásico: cajas, iconos de estado, held items, pokebola pequeña,
  borde de ventana, paletas 4..12 copiadas de la caja 3;
- batalla clásica: healthboxes dobles, textbox clásico, ventanas/animaciones
  clásicas;
- resumen clásico, cajas PC clásicas, mochila clásica en sus partes no TCG.

Cuando se juega clásico, los recursos exclusivos TCG no se usan:

- `gTcgBattleState`, `gTcgField`, `gTcgHand`, estado TCG de UI, cola de
  animaciones/mensajes TCG;
- paletas/atlas de cartas, estado de shiny cache, costes ajustados de ataques;
- tablas/const TCG en ROM y audio TCG (pueden excluirse en `MODE_CLASSIC_ONLY`).

## Estrategia

1. **Single-mode**: excluir en Makefile fuentes y assets del modo ausente.
2. **MODE_BOTH**:
   - perfiles de carga/liberación por pantalla (`TcgResources_*` /
     `ClassicResources_*`);
   - arena/scratch compartida para buffers temporales de UI mutuamente
     excluyentes (tilemaps de ventana, buffers de descompresión, buffers de
     tiles de fondo);
   - tags de sprites/paletas por modo, liberados al salir de la pantalla;
   - no compartir estado persistente del save (`TcgSaveData` permanece en
     `gSaveBlock3Ptr->tcg`).
3. **Medición**:
   - registrar pico de heap EWRAM y VRAM por perfil;
   - test/CI que compare el mapa (`pokehns.map`) y detecte aumentos de EWRAM/IWRAM;
   - test de fugas: abrir/cerrar batalla, mano y card view repetidamente y
     comprobar que `Alloc`/tile tags/paletas vuelven al nivel inicial.

## Precedente ya implementado

HandView ya omite recursos clásicos del party menu y libera
`sPartyBgGfxTilemap` tras la DMA del fondo. Es el modelo a generalizar.

## Política implementada (`ModeResources`)

`src/mode_resources.c` centraliza qué recursos de presentación pueden cargarse
según el modo y el host:

- `ModeResources_UseClassicPartyMenuAssets(viewingTcgHand)`: false en
  `MODE_TCG_ONLY` o cuando `party_menu` actúa como HandView TCG; evita cargar
  `LoadHeldItemIcons`, `LoadPartyMenuAilmentGfx`, `MenuPokeballSmall`,
  `sPartyMenuBoxes`, copias de paletas 4..12 y borde de ventana clásico.
- `ModeResources_UseTcgHandAssets(viewingTcgHand)`: false en
  `MODE_CLASSIC_ONLY`; en HandView permite liberar el buffer temporal de tiles
  del fondo tras la DMA y cargar solo 3 paletas BG de fondo.
- `ModeResources_UseClassicBattlePresentation()` /
  `ModeResources_UseTcgBattlePresentation()`: puntos de decisión para perfiles
  de batalla en fases posteriores.

Todavía queda pendiente convertir estas policies en arenas/overlays de VRAM y
heap más agresivos cuando se mida el pico real por perfil.
