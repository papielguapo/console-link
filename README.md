# CONSOLE LINK

[![Windows build and DSP checks](https://github.com/papielguapo/console-link/actions/workflows/build.yml/badge.svg)](https://github.com/papielguapo/console-link/actions/workflows/build.yml)

**Plugin VST3 de papielguapo para controlar una consola de pistas desde el Buss.**

Microvariaciones suaves por canal, HEAT nativo controlado por grupo, bypass individual y medidores estéreo. C++17 · JUCE 8 · CMake · Windows x64.

<table>
<tr><th>Channel</th><th>Buss</th></tr>
<tr><td><img src="docs/images/channel.png" alt="CONSOLE LINK Channel: ID, Tolerance, Trim y medidores" width="260"></td><td><img src="docs/images/buss.png" alt="CONSOLE LINK Buss: Tolerance global y controles HEAT" width="260"></td></tr>
</table>

Capturas del editor real con señal de prueba. Mismo tamaño en ambos modos, interfaz reescalable y ancho guardado por instancia.

## Qué hace

- **Channel:** ID determinista, Tolerance, Trim, L/R LINK, polaridad, Delta y bypass exclusivo de HEAT.
- **Buss:** Tolerance y HEAT Drive/Tone para las pistas del grupo; HPF 22 Hz, Slew, X-Talk, Mono y Delta opcionales.
- **Enlace:** ocho grupos independientes, un Buss propietario por grupo y hasta 32 Channel con IDs exclusivos. Al duplicar se busca un ID libre; un grupo lleno deja la instancia adicional en Off.
- **FOLLOW:** sigue Tolerance del Buss y oscurece el knob local, conservando el valor efectivo visible. Sin Buss vuelve al ajuste local.
- **HEAT BYPASS:** excluye una pista de HEAT. BYPASS ALL actúa sobre CONSOLE LINK en todo el grupo; no controla otros plugins.
- **Medidores:** picos de muestra L/R, RMS L/R con referencia −18 dBFS, CLIP reiniciable y correlación −1…+1.
- **Barra HEAT:** actividad residual que se expande desde el centro. No es un porcentaje de THD ni una réplica calibrada del medidor de Pro Tools.

HEAT se procesa en los Channel. Buss publica sus ajustes, sin volver a saturar el Master. Los FL HEAT externos son independientes.

## HEAT Auto Gain · 1.3

**AUTO GAIN**, en Buss, compensa en cada Channel el cambio de RMS causado por HEAT. El indicador `AG ±x.x dB` muestra la corrección realmente aplicada. Trim conserva su valor; la misma ganancia se aplica a L y R. HEAT BYPASS retira también su compensación.

Se mide la energía antes y después de HEAT, descontando DC del detector: `ganancia = sqrt(Eentrada / Esalida)`, equivalente a `10 log10(Eentrada / Esalida)` dB. No hay un único valor de compensación por posición de Drive/Tone: también depende del contenido y nivel de la pista.

Detector de 400 ms, adaptación de ganancia de 350 ms y conmutación de 5 ms, sin lookahead ni latencia adicional. Corrección limitada a ±12 dB y aprendizaje congelado por debajo de −70 dBFS RMS: el detector no sigue aumentando ganancia buscando señal en el silencio. Conserva la última corrección aprendida. La estimación empieza en unidad y necesita señal para asentarse; no iguala LUFS ni garantiza el mismo volumen percibido para cualquier sonido. No elimina el cambio tonal o los armónicos de HEAT.

Está activado en instancias nuevas. Los estados anteriores sin este parámetro lo recuperan **apagado**, conservando su nivel. Puede automatizarse desde Buss. Las mediciones y sus límites se documentan en [HEAT Auto Gain](docs/HEAT-AUTO-GAIN.md).

## Revisión de audio 1.2

Se retiraron **Global Drive, Auto-Comp y VCA Scale**, incluidos sus parámetros de automatización. Se eliminó el all-pass independiente por canal.

Tolerance utiliza dos etapas RC de fase mínima, alrededor de 120 Hz y 6,5 kHz, y microganancia. Las pequeñas variaciones de frecuencia y fase proceden de esas etapas; no se añade decorrelación all-pass aparte. L/R comparte una firma base con un desajuste limitado; LINK utiliza exactamente la misma firma.

**Es un diseño propio, no un modelo medido de una SSL 4000.** Tolerance % no representa un porcentaje físico de tolerancia de componentes.

El medidor HEAT descuenta DC y la ganancia limpia de mejor ajuste, y utiliza una escala logarítmica del residual relativo. El tono y la fase también pueden contribuir: no se identifica automáticamente como distorsión armónica. No se calcula actividad cuando HEAT no procesa.

Un recorrido optimizado para Channel estable y una sola pasada de medidores evitan trabajo innecesario. Los cambios conservan sus rampas. El coste depende del número de instancias, frecuencia, bloque y uso de HEAT; no se afirma consumo cero.

### Migrar sesiones

Los IDs de los controles que permanecen no cambian. Global Drive, Auto-Comp y VCA Scale se descartan al importar su estado antiguo. **El sonido de Tolerance cambia en 1.2**, y las automatizaciones retiradas dejan de tener efecto. Guarda una copia de tus sesiones y conserva 1.1 si necesitas recuperar exactamente su sonido.

## Instalar

Descarga el paquete Windows x64 de **Releases**, extrae `CONSOLE LINK.vst3` y colócalo en:

```text
C:\Program Files\Common Files\VST3\
```

Reinicia el DAW y vuelve a escanear si es necesario. El archivo interno `Contents/x86_64-win/CONSOLE LINK.vst3` también puede instalarse como VST3 Windows plano; evita duplicar instalaciones en distintas rutas de escaneo.

## En tu plantilla

1. Channel en las pistas; un Buss controlador al principio del Master.
2. Mismo grupo en las pistas y su Buss. El enlace necesita instancias en el mismo módulo/proceso del host; no comunica entre DAW ni procesos aislados.
3. Punto de partida: Tolerance 50 %, FOLLOW activo, HEAT Drive 0 y Quality Off / Native.
4. Conserva L/R LINK en fuentes centradas o pistas relacionadas. Si lo apagas, las diferencias quedan acotadas por el nuevo modelo.
5. Activa HEAT desde Buss y compara al mismo volumen. Excluye cualquier pista con su BYPASS.

En instancias nuevas, LINK está activo y Slew/X-Talk apagados; estados existentes conservan sus ajustes. HPF 22 Hz está activo inicialmente en Buss. Trim está visible en Channel; un Trim heredado de Buss puede restablecerse desde su menú contextual.

Clic derecho en el fondo: setup de grupo, IDs, bloqueo, opciones de Tolerance, Level Match y zoom. Rueda en selectores; doble clic para restablecer knobs; Shift/Ctrl para ajuste fino.

### Latencia

Channel y HEAT Native 1x: **0 muestras declaradas al host**. Buss con Quality Off / Native: 0. FL Resampling Quality activo en Buss: **553 muestras**, con dry, Delta y bypass alineados. Es una etapa independiente, no oversampling de HEAT ni un cambio de frecuencia del DAW. Los cambios de PDC se aplazan mientras el host informa reproducción.

## Compilar Release

Requiere Visual Studio con C++/Windows SDK, Git y CMake ≥ 3.22. JUCE `8.0.16-security` se obtiene mediante FetchContent.

```powershell
cmake -S . -B build -A x64 -DCONSOLE_LINK_BUILD_TESTS=ON
cmake --build build --config Release --target ConsoleLink_VST3 ConsoleLinkTests --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

Para JUCE local añade `-DJUCE_PATH="C:/SDK/JUCE"`. Resultado: `build/ConsoleLink_artefacts/Release/VST3/CONSOLE LINK.vst3`.

## Pruebas y escucha

Consulta [el informe y sus límites](docs/VALIDATION.md). Se separan estabilidad técnica, fase/mono, CPU y preferencia auditiva.

- Regresión: grupos, conflictos, destrucción/bypass, estados, IDs únicos, HEAT, rampas, mono, medidores y resampling.
- Audio: 32 IDs, Tolerance 41/100/200 %, FFT de 32 768 muestras a 44,1/48/96 kHz; cancelación de fase frente al algoritmo anterior.
- Estado/render: bloques 1/17/64/256/1024/8192, normal y offline.
- CPU: 32/64 Channel más sus Buss, tres frecuencias, tres bloques, HEAT Drive 0/4. Prueba serial sin GUI; no equivale al medidor de CPU del DAW.
- Escucha: mezcla sintética de 32 pistas, igualada en LUFS mediante ganancia constante, con parejas A/B ocultas. **No demuestra que toda mezcla mejore ni sustituye escuchar tu música.**

Reproducir el análisis extendido:

```powershell
python -m pip install --target work/audio-measure-env numpy soundfile pyloudnorm==0.2.0
python Tests/MakeListeningStems.py work/audit-input
cmake --build build --config Release --target ConsoleLinkEvidence --parallel 4
build/ConsoleLinkEvidence_artefacts/Release/ConsoleLinkEvidence.exe docs/validation/local work/audit-input work/audit-renders
python Tests/MatchListening.py work/audit-renders Listening-1.2
```

Sonoridad medida mediante [pyloudnorm / BS.1770-4](https://github.com/csteinmetz1/pyloudnorm). Los audios y binarios generados no se incluyen en el historial Git; las capturas seleccionadas están en `docs/images` y los paquetes publicados en Releases.

## Procedencia

Consulta [PROVENANCE.md](PROVENANCE.md). No se afirma respaldo de SSL/Avid ni equivalencia verificada con sus productos comerciales.
