# Comprobaciones de CONSOLE LINK 1.6

Windows x64, Release, JUCE 8.0.16-security, 5 de diciembre de 2026.

La compilación local termina sin warnings. La regresión DSP pasa: incluye bypass seco exacto, reactivación sin residuos de filtros/HEAT, bypass del DAW, Buss sin grupo, conservación de PDC con resampling, captura del estereoscopio post-fader sin modificar audio, mono/bloques grandes y comunicación FIFO concurrente. También se conserva la batería de pruebas previa.

## Medición local de coste

48 kHz, bloques de 256 muestras, una instancia Channel en Native, HEAT neutro, cinco pasadas de 32 segundos virtuales. Se mide el tiempo del callback; se excluyen la preparación de entrada y la lectura de la cola por la UI. Medianas del porcentaje de un núcleo respecto al tiempo de audio:

| Estado | Presupuesto de un núcleo |
|---|---:|
| DSP activo, sin captura de scope | 0,1507 % |
| DSP activo, con captura | 0,1594 % |
| Bypass, editor cerrado | 0,00255 % |
| Bypass, medidores/captura activos | 0,02545 % |

No es el porcentaje de CPU que muestra un DAW ni una garantía para otras máquinas, proyectos o configuraciones. Bypass no significa cero absoluto: siguen existiendo callbacks y comunicación de grupo. El modo resampling conserva su retardo y no está representado por la cifra Native.

Dibujo aislado del estereoscopio en imagen software, tres pasadas de 250 frames, con marcas activas comprobadas mediante píxeles: mediana 0,158 ms/frame a escala 1x y 0,198 ms/frame a 2x. A 30 Hz equivalen aproximadamente a 0,474 % y 0,594 % de un núcleo, respectivamente, en el hilo de interfaz. No incluyen el editor completo ni el compositor del DAW. Sin ventana no se dibuja ni captura el estereoscopio.

Datos: [audio](validation/scope-audio-1.6.csv), [dibujo](validation/scope-ui-1.6.csv).
