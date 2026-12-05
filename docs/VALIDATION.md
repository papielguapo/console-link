# Evidencia y límites de CONSOLE LINK 1.2

Fecha de la revisión: 5 de diciembre de 2026. Host local de prueba: Windows x64, Intel Core i7-9750H, 12 procesadores lógicos, JUCE 8.0.16-security, Release/MSVC.

## Audio y mono

Prueba reproducible en `Tests/AudioEvidence.cpp`: 32 IDs, L/R LINK apagado, Tolerance 41/100/200 %, 44,1/48/96 kHz. FFT de 32 768 muestras; bins entre 20 Hz y 20 kHz. Se compara cada ruta con el DC blocker común, sin HEAT, Trim, Level Match ni otros efectos.

| Medida en el barrido | Resultado local |
|---|---:|
| Peor pérdida mono debida únicamente a la diferencia de fase L/R, modelo 1.1 reconstruido | −0,929012 dB |
| Peor pérdida equivalente, modelo mínimo-fase 1.2 | −0,0000854 dB |
| Máxima fase diferencial L/R de 1.2 | 0,508101° |
| Máxima desviación de magnitud respecto al DC común, incluyendo Tolerance 200 % | 0,470642 dB |

Se mide `20 log10(|L+R|/(|L|+|R|))` para aislar la cancelación de fase. Esto no es una comparación de sonoridad ni demuestra preferencia musical. La referencia 1.1 es una reproducción del antiguo filtro/all-pass, no una captura de una SSL ni un null test completo de otra versión del plugin.

## Estado y render

- Restaurar el mismo estado y procesar bloques 1, 17, 64, 256, 1024 y 8192, normal/offline: error máximo medido 0 en los casos probados.
- Cuatro renders sintéticos de 32 pistas, antes/después de optimizar el recorrido de Channel: coincidencia muestra a muestra en la comprobación local.
- Regresión de propiedad de grupos, conflictos de Buss, bypass del host, destrucción, clones simultáneos, 32 IDs exclusivos, grupo lleno y redistribución/deshacer.
- Pruebas a 44,1/48/96/192 kHz, mono/estéreo, bloques variables, HEAT, resampling, RMS/CLIP, Mono y Delta.

## Actividad HEAT

Se resta DC y la ganancia limpia de mejor ajuste. La energía residual relativa se representa logarítmicamente desde −72 dB a 0 dB de relación, con puerta de señal baja y caída visual. Tono/fase también pueden contribuir: **no es THD ni porcentaje exacto de armónicos**.

En el barrido de Drive 0/2/4/8 y entrada −48/−30/−18/−6 dBFS, Tone 0, el máximo de la escala fue 0,729633; Drive 0 no iluminó la barra. No es una certificación universal de metrología.

## CPU

La herramienta serializa 32/64 Channel y 1/2 Buss, copiando buffers y sumando grupos. GUI cerrada, Quality Off, HEAT Drive 0/4, bloques 64/256/1024, 44,1/48/96 kHz. Se calienta antes de medir. Los CSV contienen tiempos de pared y presupuesto de callback, no el porcentaje del Administrador de tareas ni el reparto real del DAW.

La revisión incluye mediciones antes y después de optimizar, con repeticiones. A 48 kHz y bloque 256, una pasada optimizada dio aproximadamente 5,1 %/15,1 % de un presupuesto serial para 32 pistas (HEAT 0/+4) y 9,0 %/30,4 % para 64. Son cifras de esta máquina y esa pasada, no garantías.

Las primeras pasadas sin optimizar llegaron al presupuesto de un núcleo con 64 canales y HEAT a 96 kHz; hubo callbacks tardíos. No se afirma CPU casi cero ni ausencia de dropouts en cualquier equipo. Los percentiles de ventanas cortas tampoco garantizan tiempo real bajo toda carga.

## Escucha a igual volumen

Se generan 32 pistas sintéticas y cuatro versiones de una mezcla de 12 segundos: referencia, Tolerance, Tolerance+HEAT y algoritmo anterior. Se igualan por LUFS integrados con **ganancia constante**, sin limitador ni compresión, mediante pyloudnorm/BS.1770-4. Se producen parejas A/B con identidad oculta.

Esto permite evaluar sin confundir mayor volumen con mejor sonido. No hay un resultado de preferencia del usuario ni una prueba ABX estadística; no se afirma que todas las mezclas mejoren.

## Hosts y compatibilidad

La regresión propia y pluginval/validador VST3 son pruebas técnicas acotadas. No se afirma haber probado sesiones y renders en todos los DAW. La automatización de GitHub compila Release y ejecuta la regresión; la validación pluginval local se documenta con el binario publicado.

La versión y el SHA256 del paquete final se incluyen en su release. Los CSV seleccionados están en `docs/validation`. Los scripts para generar audio, medir y escuchar están en `Tests`.
