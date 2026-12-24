# CLUB-INFLATOR

Plugin **VST3** (Windows y macOS) que infla la mezcla: más cuerpo, densidad y presencia armónica sin subir el pico. Inspirado en el comportamiento de Oxford Inflator.

![Modo A y modo B](docs/img/club-inflator.jpg)

## Descargar el plugin compilado

1. Entra en la pestaña **Actions** de este repositorio.
2. Abre la ejecución más reciente de **Build VST3** con la marca verde en Windows o macOS.
3. Abajo, en **Artifacts**:
   - **Windows:** descarga `CLUB-INFLATOR-Instalador-Windows.exe` y ejecútalo. Copia el VST3 a su carpeta y añade un desinstalador.
   - **macOS:** descarga `CLUB-INFLATOR-macOS-VST3` y sigue el `LEEME-instalacion.txt` que viene dentro.

El instalador no lleva firma digital de pago, así que Windows SmartScreen puede avisar: **Más información › Ejecutar de todas formas**.

Los artefactos caducan a los 90 días. Para recompilar: **Actions › Build VST3 › Run workflow**. Para una descarga permanente, crea una etiqueta `v1.0.0`: el workflow publica una *Release* con el instalador y los `.zip`.

## Vista previa web

Descarga `preview/index.html` y ábrelo en el navegador: es un solo archivo, sin instalar nada. Usa las mismas ecuaciones de audio que el plugin y deja oír un loop o un archivo propio.

Para publicarla en GitHub Pages: **Settings › Pages › Source: GitHub Actions** y luego **Actions › Publicar vista previa › Run workflow**.

## Controles

| Control | Rango | Qué hace |
|---|---|---|
| Level of Inflammation | 0–100 % | Cantidad de inflado. También mueve el sándwich. |
| Mode A / B | | **A**: curva clásica tipo Inflator, más presencia. **B**: saturación suave con 2.º armónico y menos brillo. |
| Input / Output | ±12 dB | Nivel antes y después del inflado. |
| Ceiling + CLIP | −12 a 0 dB | Techo de salida. El LED avisa cuando recorta (clic para apagarlo). |
| Curve | −50 a +50 | Forma de la curva: negativo = más suave, positivo = más denso. |
| Effect / Mix | 0–100 % | Mezcla con la señal original, anterior a Input. |
| Band Split | OFF / ON | Procesa en 3 bandas (240 Hz y 2.4 kHz) para reducir intermodulación. |
| Bypass | | Sin clics, con la latencia compensada. |
| Oversampling + CLIP | 1x / 2x / 4x | Menos aliasing. El LED avisa si la entrada pasa de 0 dBFS. |

Medidor izquierdo: entrada (después de Input). Medidor derecho: salida.

Gestos: arrastrar; **Shift** = ajuste fino; doble clic = valor por defecto; rueda; clic en el nombre de la perilla o clic derecho = escribir el valor.

## Compatibilidad

- FL Studio, Ableton Live, Cubase, Reaper, Studio One, Bitwig y otros DAW con VST3 de 64 bits.
- **Pro Tools no carga VST3**: necesita formato **AAX**, que exige el SDK y la firma de Avid/PACE.
- macOS 10.15+ (binario universal Intel + Apple Silicon) y Windows 10/11 x64.
- Latencia informada al host: 0 muestras a 1x, 49 a 2x y 61 a 4x.

## Cómo está hecho

```
Source/dsp/ClubShaper.h        curvas A y B, bandas (C++ puro)
Source/dsp/InflatorEngine.*    oversampling, mix, techo, bypass, medidores
Source/PluginProcessor.*       parámetros, estado, undo/redo, presets
Source/PluginEditor.*          ventana del plugin
Source/gui/                    perillas, fader, medidores, pantalla y sándwich
Resources/                     arte y tipografía
Tests/Tests.cpp                pruebas de audio y de estado
installer/                     instalador de Windows (Inno Setup)
preview/                       vista previa web (src/ + index.html generado)
tools/pack_preview.py          regenera preview/index.html
.github/workflows/             compilación y GitHub Pages
```

Flujo de señal:

```
in ─► oversampling ─► Input ─► 0 dBFS ─► [3 bandas] ─► curva A/B × Level ─► Mix ─► Output ─► Ceiling ─► decimación ─► Bypass ─► out
```

GitHub Actions descarga **JUCE 8.0.12** (con el SDK de VST3) durante la compilación. Compilar en tu equipo es opcional:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Licencias

- **JUCE 8** tiene doble licencia: AGPLv3 o licencia JUCE (el nivel Starter es gratuito hasta cierto límite de ingresos). Revisa [sus condiciones](https://juce.com/legal/juce-8-licence/) antes de distribuir o vender el plugin.
- La tipografía del panel deriva de Roboto (SIL OFL, `Resources/ClubPanel-OFL.txt`).
- La curva del modo A usa la aproximación pública medida por la comunidad; no contiene código de Sonnox. Oxford Inflator es marca de su propietario y este proyecto no está afiliado a él.
