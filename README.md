# ENDUCOLORANTE

*Un poco más de carácter en cada sonido.*

Character Enhancer VST3 (C++17 / JUCE 8.0.6) para FL Studio: aporta brillo, calidez, pulido y una textura sutil a voces e instrumentos melódicos con **seis controles**:
CHARACTER, GLOW, BODY, GRAIN, MIX y OUTPUT. Especificación y estado: [`docs/ENDUCOLORANTE_MASTER_SPEC.md`](docs/ENDUCOLORANTE_MASTER_SPEC.md).

> **Estado: Fase 1 de 7 (fundación).** Existen la estructura del proyecto, la entrada/salida estéreo, los seis parámetros automatizables, el suavizado,
> la protección contra denormals y el guardado/restauración del estado. **El procesamiento de carácter (GLOW, BODY, GRAIN, detector adaptativo) todavía NO existe**:
> el plugin deja pasar el audio sin cambios y solo aplica la ganancia OUTPUT.

## Compilar

Requisitos: CMake 3.22+, Git, compilador C++17 (Visual Studio 2022 / Xcode). JUCE 8.0.6 se descarga solo.

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel --target ENDUCOLORANTE_VST3
cmake --build build --config Release --target EnduFoundationTests
ctest --test-dir build -C Release --output-on-failure
```

GitHub Actions (`.github/workflows/build.yml`) hace lo mismo en `windows-latest` y sube `ENDUCOLORANTE-VST3-Windows`.
**El nombre del repositorio en GitHub no debe terminar en punto ni llevar espacios** (rompe el Checkout en Windows).
