# FLUX - Multi-Instrument VST (v0.2.0, sintetizadores y Libreria)
Dj. Nelson "El Niño"

## Compilar en Windows 10/11
Opcion A, en tu PC:
1. Instala Visual Studio 2022 Community ("Desarrollo para el escritorio con C++"), CMake y Git.
2. Doble clic en `compilar_windows.bat` (la primera vez descarga JUCE).

Opcion B, sin instalar nada: sube el CONTENIDO de esta carpeta (incluida `.github`) a un
repositorio de GitHub, abre Actions > FLUX Windows y descarga el artefacto `FLUX-VST3-Windows`.

## Instalar
Copia la carpeta `FLUX.vst3` a `C:\Program Files\Common Files\VST3` y vuelve a escanear
plugins (FL Studio: Options > Manage plugins > Find installed plugins).

## Que funciona
- 74 presets de sintesis en Bass, Keys, Lead, Pad, Pluck, Brass, FX y Arp
- Libreria: categorias, buscador, favoritos, guardar presets propios (Documentos/FLUX/Presets)
- Arpegiador en los presets Arp (tempo del proyecto)
- Knobs Cutoff, Resonance, Filter Env, Pitch, Volume y Pan (automatizables)
- Teclado, MIDI, sustain, acorde mayor, pitch bend, polifonia, medidores y visualizador

## Que NO esta hecho
- Guitar y Vocal: necesitan muestras; todavia no hay carga de muestras
- Sonidos acusticos realistas, y el objetivo de 300 presets por categoria
- Clasificacion por genero, articulacion e intensidad; fotos distintas de Guitar
- Efectos, amp, cabinet, mic, Edit, Piano Roll, Slide, WAV, arrastre, Store, instalador

## Verificacion
Compilado y probado solo en Linux (`Tests/FluxTest.cpp`). NO probado en Windows ni en
FL Studio, Cubase o Ableton.

## Antes de vender
- "Fender Twin" es marca registrada: usa un nombre propio o consigue licencia.
- Las fotos son recortes de tu imagen de referencia, en baja resolucion. Sustituyelas en
  `Assets/` por fotos sobre las que tengas derechos.
- JUCE requiere cumplir su licencia (https://juce.com/get-juce).
