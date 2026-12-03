# ENDUCOLORANTE — Documento maestro

*Un poco más de carácter en cada sonido.* (El nombre anterior del proyecto no se usa en ningún archivo.)

## 1. Producto
Character Enhancer VST3 ligero para voces (principal) e instrumentos melódicos. Un único carácter sonoro: brillo sin agresividad, calidez, pulido, control de sibilancias. Seis controles; sin modos.

## 2. Cadena DSP prevista
Entrada → etapa de entrada → detector adaptativo (RMS, energía de agudos, transientes; analiza la señal ORIGINAL) → GLOW (≈4–14 kHz) → BODY → GRAIN → mezcla → etapa de salida. Oversampling 2x solo en etapas no lineales. Estéreo.

## 3. Controles (únicos expuestos)
| Id | Nombre | Rango | Defecto | Función |
|---|---|---|---|---|
| `character` | CHARACTER | 0–100 % | 60 | Intensidad global (escala los tres módulos conservando sus ajustes) |
| `glow` | GLOW | 0–100 % | 50 | Brillo armónico |
| `body` | BODY | 0–100 % | 50 | Densidad armónica |
| `grain` | GRAIN | 0–100 % | 25 | Textura |
| `mix` | MIX | 0–100 % | 100 | Original / procesada |
| `output` | OUTPUT | −12…+12 dB | 0 | Ganancia de salida |
Los valores por defecto son una propuesta de la Fase 1; se ajustarán al oído en las fases 2–4. Los ids son estables (automatización y estado).

## 4. Estructura de archivos (Fase 1)
```
Source/PluginProcessor.{h,cpp}   procesador (estéreo, APVTS, estado, suavizado de OUTPUT)
Source/PluginEditor.{h,cpp}      editor PROVISIONAL (solo identifica el plugin; interfaz definitiva = Fase 5)
Source/Parameters/ParameterLayout.h
tests/FoundationTests.cpp        pruebas con el procesador real de JUCE
CMakeLists.txt  .github/workflows/build.yml  docs/  README.md
```
`Source/DSP/` (AdaptiveDetector, GlowProcessor, BodyProcessor, GrainProcessor) se creará en las fases 2–3; no se crean archivos vacíos.

## 5. Decisiones
- **D1** Espacio de nombres `enducolorante`; el procesador solo acepta estéreo→estéreo (FL Studio lo gestiona).
- **D2** Parámetros en unidades reales (0–100 %, dB) con textos formateados; `ParameterID` con versión 1.
- **D3** `processBlock`: `ScopedNoDenormals`, sin reservas de memoria, lectura de parámetros por puntero atómico, OUTPUT suavizado 20 ms (rampa lineal).
- **D4** En la Fase 1 OUTPUT ya actúa sobre el audio solo para demostrar que los parámetros llegan al hilo de audio; la Fase 4 lo integra en la etapa de salida con la compensación de ganancia.
- **D5** Estado: XML del APVTS con tipo `ENDUCOLORANTE_STATE`; estado ajeno o dañado se ignora.
- **D6** JUCE 8.0.6 fijado por `FetchContent`; sin dependencias extra (en la Fase 2 se añadirá `juce_dsp` si se usa oversampling).

## 6. Fases
| Fase | Contenido | Estado |
|---|---|---|
| 1 Fundación | CMake, VST3, E/S estéreo, parámetros, estado, pruebas, workflow | Código y pruebas hechos; VST3 sin compilar (ver §7) |
| 2 Módulos DSP | GLOW, BODY, GRAIN independientes | PENDIENTE |
| 3 Motor adaptativo | RMS, agudos, transientes; conexión a módulos | PENDIENTE |
| 4 Character engine | CHARACTER, MIX, OUTPUT, compensación | PENDIENTE |
| 5 Interfaz | Diseño definitivo (carbón + champagne), medidores | PENDIENTE |
| 6 Pruebas | Sample rates, buffers, CPU, clipping, estado, estabilidad en FL Studio | PENDIENTE |
| 7 Versión final | Presets, documentación, VST3 final | PENDIENTE |

## 7. Estado y verificación (Fase 1) — honesto
| Elemento | Estado | Verificación |
|---|---|---|
| Entorno | Ubuntu 24.04, g++ 13.3, clang 18.1.3, CMake 3.28.3, JUCE 8.0.6 (en `/home/claude/JUCE`) | inspeccionado |
| Procesador, parámetros, estado, `PluginEditor` | HECHO | **COMPILADOS y ENLAZADOS de verdad** con los módulos de JUCE (core, events, data_structures, graphics, gui_basics, audio_basics, audio_processors; sin audio_devices ni las extensiones X11 que faltan en el entorno) |
| `FoundationTests` (bus estéreo, 6 parámetros con ids/rangos/defectos/textos, rango recortado, paso de audio idéntico bit a bit a 22.05–192 kHz con bloques 1–4096, ganancia OUTPUT ±exacta, automatización sin saltos, 0 reservas en `processBlock`, denormals, guardar/restaurar estado, estado dañado/ajeno/parcial) | PASAN | Ejecutadas localmente. Mutación comprobada: quitar la rampa de OUTPUT hace fallar la prueba de automatización |
| `CMakeLists.txt` + `juce_add_plugin` + objetivo `ENDUCOLORANTE_VST3` | ESCRITO | **No ejecutado**: `juceaide` no compila aquí (faltan cabeceras X11/ALSA); lo ejecutará el CI |
| Envoltorio VST3 (`juce_audio_plugin_client`), versión Standalone | ESCRITO (vía CMake) | **No compilado** |
| Workflow de GitHub Actions | ESCRITO, YAML válido | **No ejecutado** |
| Apertura en FL Studio | — | **No realizada** |
| Interfaz | Provisional (texto) | Compilada; no vista en pantalla |
| Procesamiento de carácter | NO EXISTE | — |

Ubicación prevista del VST3 en el CI: `build/ENDUCOLORANTE_artefacts/Release/VST3/ENDUCOLORANTE.vst3` (el workflow lo localiza con `find`).
