# Validación de CONSOLE LINK 1.3.0

5 de diciembre de 2026 · Windows x64 · Release/MSVC · JUCE 8.0.16-security.

- Compilación local: **0 warnings**.
- Regresión DSP completa: **PASS**, incluyendo grupos/propiedad, conflictos, bypass del DAW, IDs exclusivos, duplicación concurrente, setup/deshacer, estado, mono, estéreo, cuatro sample rates, rampas, medidores y resampling.
- HEAT Auto Gain: **405 combinaciones PASS**; cambio RMS sin compensar −10,9404 a +8,21737 dB; máximo error estacionario compensado 0,0169249 dB. Estéreo desigual, banda ancha, silencio, bypass, Drive cero, estado antiguo y partición de bloques también pasan. [Datos, fórmula y límites](HEAT-AUTO-GAIN.md).
- Pluginval **1.0.4**, strictness **10**, semilla 123456: **SUCCESS**, salida **0**, pruebas de GUI activas, ninguna desactivada manualmente.
- Pluginval **2.0.0-beta3**, strictness **10**, semilla 123456, **rtcheck enabled**: **SUCCESS**, salida **0**; validador VST3 integrado salida **0**. Los tests no aplicables al formato pueden ser omitidos por la propia herramienta.
- Capturas reales Channel/Buss: generadas y revisadas, AUTO GAIN legible; medidores RMS/CLIP y tamaño reescalable verificados por el ejecutable de preview.

SHA256 del DLL Windows validado e instalado:

```text
9152A4A26B2A39B7641047225051C8C7D65D0435771C80D42055D81449B84859
```

Código C++: commit `d79ec76f3e6f29fa4937bf28fa3f1a5d106b48b4`. Los cambios posteriores de capturas/documentación no modifican el binario. [Compilación Windows independiente y regresiones en GitHub Actions](https://github.com/papielguapo/console-link/actions/runs/47532391315).

La evidencia de [la revisión 1.2](VALIDATION.md) es histórica y sigue disponible para reproducir sus barridos y pruebas de escucha desde esa versión. No equivale al coste actual con Auto Gain activado. Ninguna de estas comprobaciones certifica fidelidad a una SSL, preferencia musical ni compatibilidad universal con todos los DAW.
