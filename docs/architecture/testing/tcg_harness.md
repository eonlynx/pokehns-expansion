# Harness nativo TCG

## Ubicación y ejecución

- Fuente: `test/tcg_host/main.c` y stubs en `test/tcg_host/stub/`.
- Ejecución recomendada en este entorno:

```sh
make -C test/tcg_host run
```

o compilando manualmente con `gcc` los módulos puros (`tcg_hand`, `tcg_turn`,
`tcg_field`, `tcg_trainer_rules`, `tcg_trainer_cards`, `tcg_flow`,
`tcg_attack_rules`, `tcg_save`, `tcg_shiny`, `tcg_world`, `tcg_challenges`,
`tcg_wins`, `tcg_evolution_rewards`, `tcg_text`) y `main.c`.

Estado actual esperado: **2,720 checks, 0 failures** (hasta que se añadan
nuevos tests en fases posteriores).

## Qué cubre

- Límites de mano y conservación de cartas.
- Turnos, apertura rival-first y guardas de flujo.
- Reglas de Trainer/Supporter/costes/objetivos.
- Inmunidades/condiciones de estado.
- Reglas de ataque, escalado de daño y metadatos de movimientos.
- Catálogo/fuentes de poderes.
- Correlación GBS/TCG y guardas de animaciones.
- Checks estáticos de contrato de UI/arquitectura mediante lectura de fuentes.

## Limitaciones actuales

- Muchas comprobaciones de UI son `strstr` sobre el código fuente; detectan
  cambios de implementación pero no sustituyen pruebas de comportamiento.
- `src/tcg.c`, `src/tcg_mon.c` y la UI de GBA no se enlazan en el host; se
  representan con stubs/asserts.
- El README histórico hablaba de 961 checks de la fase 2; el número actual es
  2,720.

## Próximos pasos

- Añadir pruebas de comportamiento para reglas de cartas/efectos y decks.
- Mantener asserts de contrato para macros `GAME_MODE_SUPPORT` y para que
  `MODE_CLASSIC_ONLY`/`MODE_TCG_ONLY` compilen sin símbolos del modo ausente.
- Validar el pipeline de datos (`audit_tcg_data.py`, `validate_all_decks.py`,
  `generate_tcg_data.py --strict`) en CI.
