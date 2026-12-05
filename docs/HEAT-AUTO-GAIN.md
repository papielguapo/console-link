# HEAT Auto Gain · CONSOLE LINK 1.3

> Documento histórico de 1.3. HEAT Auto Gain se ha retirado en 1.4; estos datos no describen la versión actual.

El ajuste compara HEAT con su propia entrada en cada Channel, después de Tolerance y Trim. No compara el Channel con la mezcla del Buss. El Buss publica el interruptor, Drive y Tone; no procesa una segunda saturación.

## Fórmula y tiempos

El detector elimina una media de DC de 1 Hz por lane, acumula la media de energías L/R y filtra con `a = exp(-1 / (0.400 * sampleRate))`:

```text
Ein[n]  = a * Ein[n-1]  + (1-a) * mean(xAC²)
Eout[n] = a * Eout[n-1] + (1-a) * mean(heatRawAC²)
gTarget = clamp(sqrt(Ein / Eout), 10^(-12/20), 10^(12/20))
g[n]    = gTarget + exp(-1 / (0.350 * sampleRate)) * (g[n-1] - gTarget)
y       = lerp(input, heatRaw * lerp(1, g, autoGainMix), heatMix)
```

La raíz se actualiza cada 64 frames, con contador continuo entre bloques. Los detectores tampoco se reinician al comenzar un bloque: partir un render de otro modo produce la misma secuencia. Hay una sola corrección estéreo, manteniendo el balance que sale de HEAT. El residual visual HEAT se calcula antes de esta compensación.

`autoGainMix` y `heatMix` usan rampas de 5 ms. Bypass de HEAT retira ambas cosas. Drive 0 termina en unidad tras sus rampas. Se congela el objetivo si Ein ≤ −70 dBFS RMS o la energía de salida es demasiado pequeña; no se divide por cero ni se aprende de silencio. El límite ±12 dB es una protección, no una calibración universal de HEAT.

## Prueba reproducible

```powershell
cmake -S . -B build -A x64 -DCONSOLE_LINK_BUILD_TESTS=ON
cmake --build build --config Release --target ConsoleLinkHeatAutoGain
.\build\ConsoleLinkHeatAutoGain_artefacts\Release\ConsoleLinkHeatAutoGain.exe heat-autogain.csv
```

`Tests/HeatAutoGainChecks.cpp` recorre 405 combinaciones: 44,1/48/96 kHz; Drive −10/−6/0/+6/+10; Tone −10/0/+10; entrada sinusoidal de pico −36/−18/−6 dBFS; 100 Hz/1 kHz/10 kHz. Mide RMS AC total, incluyendo armónicos, durante el último segundo de seis. No mide solamente la fundamental. Se comprueba además señal de banda ancha, silencio, balance estéreo desigual, bypass, Drive cero, conmutación, estado, publicación antes del primer bloque y particiones de bloque 1/17/64/256/1024/8192.

Los datos de CPU y escucha de la revisión 1.2 siguen siendo evidencia histórica con Auto Gain ausente. No representan el consumo de esta función ni demuestran una preferencia musical. La compensación RMS evita confundir parte del cambio de nivel con el efecto; el juicio musical sigue requiriendo escuchar.

## Resultado local · 5 de diciembre de 2026

Windows x64, Release/MSVC, JUCE 8.0.16-security. En las 405 combinaciones anteriores:

| Medida | Resultado |
|---|---:|
| Variación RMS de HEAT sin Auto Gain | −10,9404 a +8,21737 dB |
| Máximo error RMS compensado, último segundo tras asentarse | 0,0169249 dB |
| Diferencia de render al cambiar partición de bloque | 0 muestras distintas |

La amplitud de entrada indicada en el CSV es **de pico**; una senoide tiene su RMS 3,0103 dB por debajo. El CSV conserva el cambio relativo de RMS AC, con DC descontado. El detector no anticipa el futuro: al arrancar o cambiar de sonido hay una adaptación gradual y estos errores estacionarios no describen ese transitorio. Los ±12 dB cubren este barrido, no cualquier señal posible.

Datos completos: [heat-autogain.csv](validation/heat-autogain.csv). La prueba también pasa estéreo desigual, banda ancha, silencio, rampas, bypass, estado antiguo y publicación desde Buss antes de audio.

## Coste adicional medido

Microbenchmark del núcleo HEAT estéreo, 48 kHz, Drive +6 / Tone +2, 6000 bloques de 256 frames (32 segundos virtuales), señal precalculada y acumulador común. Tres alternancias Off/On sin compilación ni validadores concurrentes: mediana 0,0937554 s sin Auto Gain y 0,117023 s con él, aproximadamente **25 % más tiempo de este núcleo**. Equivale aquí a 0,293 % frente a 0,366 % del presupuesto de un núcleo para un Channel. Datos: [heat-autogain-cpu.txt](validation/heat-autogain-cpu.txt).

Es una ventana corta del núcleo, no una sesión del DAW: no incluye Tolerance, GUI, medidores ni reparto de pistas entre hilos. No se convierte en una promesa de CPU para una plantilla de 32/64 pistas. No se añade otra instancia de saturación, oversampling, buffers dinámicos ni lookahead. La raíz se evalúa cada 64 frames, no en cada muestra.
