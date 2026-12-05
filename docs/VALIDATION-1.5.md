# Validación de CONSOLE LINK 1.5.0

5 de diciembre de 2026 · Windows x64 · Release/MSVC · JUCE 8.0.16-security.

- Compilación local: **0 warnings**.
- Regresión DSP completa: **PASS**, incluyendo grupos/propiedad, conflictos, bypass del DAW, IDs exclusivos, duplicación concurrente, setup/deshacer, estado, mono, estéreo, cuatro sample rates, rampas, medidores y resampling.
- TRIM de salida a +6 dB produce la salida de HEAT multiplicada por la ganancia correspondiente, con error máximo permitido de 3e−7 por muestra. No cambia la forma de la saturación. PREAMP permanece antes de HEAT y sí modifica su respuesta no lineal.
- Los picos L/R y el RMS L/R aumentan +6 dB al subir el fader +6 dB (tolerancias del test: 0,01 y 0,03 dB). La correlación permanece equivalente con ganancia común, tolerancia 1e−5.
- Rampa de salida de 18 ms comprobada. JUCE convierte el tiempo a un número entero de muestras; la comprobación admite el redondeo de una muestra.
- Delta compara la señal final con TRIM frente al dry original. El bypass individual llega a dry exacto en 5 ms, incluye TRIM y no modifica otras pistas ni los flags globales. También funciona con VCA Off y desde la primera muestra tras restaurar un estado de bypass.
- Umbral de pico por encima de 0 dBFS comprobado independientemente en L/R. La interfaz muestra tramo rojo por encima de 0; **no tiene LEDs de clip**. La API interna de detección de pico se conserva.
- Estados anteriores reciben `postTrim` a 0 dB. El zoom anterior se convierte de ancho lógico 260 a 360 para conservar el tamaño de los paneles. El nuevo estado guarda `editorDesignWidth=360` y `soundRevision=5`, manteniendo XML `version=1`.
- Pluginval **1.0.4**, strictness **10**, semilla 123456: **SUCCESS**, salida **0**, GUI activa, ninguna prueba desactivada manualmente.
- Pluginval **2.0.0-beta3**, strictness **10**, semilla 123456, **rtcheck enabled**: **SUCCESS**, salida **0**; validador VST3 integrado salida **0**. La herramienta puede omitir automáticamente tests no aplicables al formato.
- Capturas reales revisadas: mismos tamaños en Channel/Buss, PREAMP, fader derecho TRIM, bypass cuadrado grande centrado sobre la franja, HEAT BYPASS largo en Buss, picos L/R verticales sin LEDs y bloque horizontal solo RMS/correlación. Todos los medidores de nivel y correlación leen la salida final post-fader; la barra HEAT representa actividad interna.

PREAMP conserva el ID `localTrim`, con rango ampliado a −24…+24 dB. Los valores guardados en dB se conservan; una automatización normalizada antigua puede cambiar de correspondencia al ampliar el rango. El nuevo fader usa `postTrim`, −12…+12 dB y paso 0,1 dB, defecto 0 dB.

SHA256 del DLL Windows validado:

```text
EFC49A02D2F51CDB52FF79BB55D8BCC1C0E229E170F91A278F9A11A9DEC532CC
```

Fuente del producto: `4fb4094e3fa948005786ee266020e0d2c31229e0`; ajuste de redondeo del test: `43f3ea2e3be153d1b68232b508fb9c643a5336cd`. Este último no modifica el binario VST3. [Compilación Windows independiente y regresión DSP](https://github.com/papielguapo/console-link/actions/runs/47549218767).

No se añaden oversampling, lookahead ni latencia por estos controles. Quality Off / Native conserva 0 muestras; las opciones de resampling mantienen su latencia previa. No se repite aquí la matriz de CPU de 32/64 pistas: los datos de revisiones anteriores son históricos, y no certifican el consumo de esta versión ni compatibilidad universal con todos los DAW. Los picos son de muestra, no true peak.
