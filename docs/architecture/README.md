# Arquitectura del proyecto

Este directorio documenta la arquitectura real del modo TCG y su convivencia
con el modo clásico. El inventario histórico de la migración vive en
`docs/archive/tcg_migration_baseline.md` y no debe usarse como referencia de
código actual.

## Mapa de documentación

- [`game_modes.md`](game_modes.md): macros de compilación, modo activo y reglas
  de convivencia clásico/TCG.
- [`tcg/overview.md`](tcg/overview.md): módulos TCG, dependencias y puntos de
  integración con el engine.
- [`tcg/battle_flow.md`](tcg/battle_flow.md): ciclo de batalla TCG, turnos,
  energía, checkup, debilitados y promoción.
- [`tcg/card_model_and_data.md`](tcg/card_model_and_data.md): modelo de carta,
  datos generados y pipeline de herramientas.
- [`tcg/card_view.md`](tcg/card_view.md): `CardView` compartido, variantes,
  estados, animaciones y contrato de render.
- [`tcg/battle_ui.md`](tcg/battle_ui.md): board TCG, healthbox singles,
  mensajes, energía y layout de ventanas.
- [`tcg/hand_view.md`](tcg/hand_view.md): mano TCG sobre `party_menu`.
- [`tcg/resources_and_memory.md`](tcg/resources_and_memory.md): presupuesto
  EWRAM/IWRAM/VRAM y reutilización de recursos entre modos.
- [`tcg/save_and_modes.md`](tcg/save_and_modes.md): guardado, selección de modo
  en nueva partida y compatibilidad.
- [`testing/tcg_harness.md`](testing/tcg_harness.md): harness nativo y checks de
  arquitectura/reglas.
- [`tcg/maintainability.md`](tcg/maintainability.md): reglas de dependencias,
  validadores, convenciones y evolución recomendada.
- [`tcg/options_integration.md`](tcg/options_integration.md): efecto de cada
  opción del menú en modo TCG y modo clásico.
- [`tcg/trainer_ai.md`](tcg/trainer_ai.md): niveles de IA TCG derivados de los
  flags de IA clásicos de cada entrenador.

## Capas

1. **Engine compartido**: guardado base, mundo, turnos de batalla, movimientos,
   animaciones, audio y utilidades de ventanas/BG/OAM.
2. **Modelo/reglas TCG**: `src/tcg*.c` puros sin dependencia de ventanas ni
   sprites. Incluye cartas, mazos, reglas de ataque/trainer, campo, mano, turno,
   guardado TCG y progreso.
3. **Presentadores/adaptadores de modo**: traducen el estado del modelo a las
   APIs del engine y de las vistas. Deben ser el único punto que conoce tanto
   reglas de modo como el engine.
4. **Vistas TCG**: `tcg_battle_ui`, `tcg_message`, `tcg_visual`, `CardView` y
   `HandView`. No contienen reglas de cartas.
5. **Integración clásica**: ramas y hooks en archivos vanilla; deben quedar
   aislados detrás de `GameMode_*`/macros y, cuando sea posible, en módulos
   adaptadores propios.

## Regla de oro de render

Cualquier ventana BG0 compartida entre carta, mensajes y overlays debe usar el
contrato centralizado en `TcgCardRaise_*`/`CardView`:

1. Dibujar tiles de ventana y construir el tilemap en WRAM.
2. Después de `BuildOamBuffer`, encolar el tilemap BG0 y el commit de scroll de
   forma atómica (`TcgCardRaise_FlushTilemap` / equivalente de `CardView`).
3. Resolver el scroll y el clip `WIN0` en VBlank desde el estado comprometido.

No se debe escribir `BG0VOFS` directamente desde el flujo de input de una vista.
