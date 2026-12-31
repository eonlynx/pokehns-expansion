# TCG native host harness

Harness nativo versionado para los módulos TCG puros y comprobaciones de
contrato de integración.

## Qué se prueba

`main.c` ejecuta **2,708 checks** (estado actual) que cubren:

- límites de mano, conservación de cartas y robo inicial;
- propiedad de turnos, apertura rival-first y guardas de flujo;
- reglas de Trainer/Supporter, selección de objetivos y cancelación;
- inmunidades de estado, reglas de ataque y escalado de daño;
- invariantes de catálogo/Power y fuentes TCG;
- correlación GBS/música TCG y guardas de animaciones de batalla;
- aislamiento no-TCG en resumen, mochila, audio y resync de batalla;
- contratos estáticos de UI TCG: `CardView`/transición de carta compartida,
  HandView sobre `party_menu`, CANCEL en BG2, dim gradual, commit de tilemap,
  recursos no-TCG omitidos en HandView, etc.

El detalle de arquitectura y convenciones está en
`docs/architecture/testing/tcg_harness.md`.

## Módulos puros enlazados

- `src/tcg_hand.c`
- `src/tcg_turn.c`
- `src/tcg_field.c`
- `src/tcg_trainer_rules.c`
- `src/tcg_trainer_cards.c`
- `src/tcg_flow.c`
- `src/tcg_attack_rules.c`
- `src/tcg_save.c`
- `src/tcg_shiny.c`
- `src/tcg_world.c`
- `src/tcg_challenges.c`
- `src/tcg_wins.c`
- `src/tcg_evolution_rewards.c`
- `src/tcg_text.c`

`src/tcg.c`, `src/tcg_mon.c` y las vistas GBA se representan mediante stubs y
asserts estáticos.

## Ejecución

```sh
make -C test/tcg_host run
```

o, con `gcc` en `PATH`:

```sh
python3 test/tcg_host/run_tests.py
```

En entornos donde `run_tests.py` tenga problemas de rutas, compilar
manualmente con `gcc` y los stubs de `test/tcg_host/stub/`, salida en
`build/tcg_host_test/`.
