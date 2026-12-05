# Validación de CONSOLE LINK 1.4.0

5 de diciembre de 2026 · Windows x64 · Release/MSVC · JUCE 8.0.16-security.

- Compilación local: **0 warnings**.
- Regresión DSP completa: **PASS**, incluyendo grupos/propiedad, conflictos, bypass del DAW, IDs exclusivos, duplicación concurrente, setup/deshacer, estado, mono, estéreo, cuatro sample rates, rampas, medidores y resampling.
- El parámetro `heatAutoGain` ya no existe en APVTS y se descarta al importar estados antiguos. La regresión inyecta ese parámetro y comprueba su retirada. Se han eliminado el detector de compensación, la ganancia adaptativa y la lectura AG.
- El núcleo `NativeHeat.h` se ha restaurado desde la revisión 1.2 (`069335c`): Drive/Tone y el medidor de actividad conservan el comportamiento nativo sin la compensación añadida en 1.3.
- Pluginval **1.0.4**, strictness **10**, semilla 123456: **SUCCESS**, salida **0**, GUI activa, ninguna prueba desactivada manualmente.
- Pluginval **2.0.0-beta3**, strictness **10**, semilla 123456, **rtcheck enabled**: **SUCCESS**, salida **0**; validador VST3 integrado salida **0**. Los tests no aplicables al formato pueden ser omitidos por la propia herramienta.
- Capturas reales Channel/Buss revisadas: Buss con dos botones centrados **Δ / BYPASS** y Channel sin indicador AG. Medidores RMS/CLIP y editor reescalable verificados por el ejecutable de preview.

Los botones HPF, Slew, Mono y X-Talk se han retirado de la interfaz; sus parámetros y estados se conservan para compatibilidad. Esta retirada de botones no modifica sus filtros ni automatizaciones anteriores. La retirada de HEAT Auto Gain sí cambia el nivel de las sesiones que lo utilizaran.

SHA256 del DLL Windows validado:

```text
325C7183B31E547FBFC7B5EC755F86967450D134BECCDD2A6DFAF7D0D1822F93
```

Código C++: commit `03412b32efa990b4e4e14f35b882d9a6b8e644c3`. Las actualizaciones posteriores de capturas y documentación no modifican el binario. [Compilación Windows independiente y regresión en GitHub Actions](https://github.com/papielguapo/console-link/actions/runs/47544363603).

Los resultados de [Auto Gain 1.3](HEAT-AUTO-GAIN.md) y [su validación](VALIDATION-1.3.md) son históricos. No describen la versión 1.4 ni prueban fidelidad a una SSL, preferencia musical o compatibilidad universal con todos los DAW.
