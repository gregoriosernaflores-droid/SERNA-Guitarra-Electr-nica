# SERNA – Guitarra Electrónica (Rasgueo & Punteo para Cumbia Sureña)

## Estructura
    SERNA/
      CMakeLists.txt          configuración de JUCE y VST3
      compilar.bat            compila con doble clic
      Assets/arte.png         logo y guitarra (recortados de tu imagen)
      Source/core/            sonido, en C++ puro
        Params.h  Voice.h (cuerda sintetizada o muestra WAV)  Patterns.h
        Harmony.h  StrumEngine.h  LeadEngine.h  Effects.h  Engine.h
      Source/plugin/          PluginProcessor.h/.cpp  PluginEditor.h/.cpp
      Tests/render_demo.cpp   prueba del sonido sin JUCE

No tienes que copiar y pegar: descomprime y los archivos ya están en su lugar.

## 1. Instalar (una sola vez)
1. Visual Studio 2022 Community con "Desarrollo para el escritorio con C++".
2. CMake 3.22 o superior (marca "Add to PATH").
3. Git para Windows.

## 2. Compilar
Descomprime en una ruta corta, por ejemplo C:\SERNA, y haz doble clic en compilar.bat.
La primera vez descarga JUCE 8.0.4 (necesita internet) y tarda varios minutos.
En Visual Studio también puedes abrir build\SernaGuitarra.sln.

## 3. Instalar el VST3
Copia la carpeta completa "SERNA Guitarra Electronica.vst3" desde
build\Serna_artefacts\Release\VST3 a C:\Program Files\Common Files\VST3 (pide administrador).

## 4. Probar en FL Studio
1. Options > Manage plugins > Find installed plugins.
2. Busca "SERNA Guitarra Electronica", márcalo y añádelo al Channel rack.
3. Mantén un acorde (La-Do-Mi = La menor) en el teclado o en el Piano roll y pulsa Play.
4. Con "Mantener" activado el acorde sigue sonando al soltar las teclas.
5. Con "Sync DAW" activado usa el tempo de FL; desactivado usa el control BPM.
En el Piano roll, escribe un acorde largo por compás: el plugin toca el ritmo.

## Controles
- Modos: Rasgueo + Punteo, Solo Punteo, Solo Rasgueo, Manual (tú tocas las notas).
- Tonalidad Auto sigue el acorde; también puedes fijarla (mayor o Menor).
- Manual: notas ligadas a 1 o 2 semitonos hacen hammer-on / pull-off.
- Rueda de modulación = vibrato; pitch bend = ±2 semitonos; pedal = sustain.
- Menú: guardar y cargar presets (.serna) y cargar muestras.

## Muestras reales (opcional)
Una carpeta con WAV cuyo nombre empiece por la nota MIDI: 40.wav, 45_la.wav, 50.wav...
(40 = Mi grave). Ideal: una cada 3 o 4 semitonos de 40 a 84, máximo 8 s.
Sin muestras, suena la síntesis. Usa solo muestras que tengas derecho a usar.

## Editar ritmos
En Source/core/Patterns.h cada patrón es un texto de 16 semicorcheas:
D/U abajo/arriba, d/u suave, X/x apagado, B/F bajo, T trémolo, 0-5 cuerda, . dejar sonar.

## Licencia de JUCE
Antes de vender o distribuir el plugin revisa la licencia de JUCE (AGPL o comercial).
