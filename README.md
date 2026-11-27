# VozPro – Channel strip vocal (VST3 / Standalone)

Cadeia de processamento (nesta ordem):
1. Ganho de entrada
2. Filtro passa-altas (20–400 Hz)
3. EQ: Calor (shelf 200 Hz), Presença (peak 3.5 kHz), Brilho (shelf 10 kHz)
4. De-esser (reduz só a banda de sibilância)
5. Compressor + make-up
6. Saturação (tanh)
7. Delay (tempo, feedback filtrado e mix)
8. Reverb
9. Ganho de saída

## Compilar

Requisitos: CMake 3.22+, Git, compilador C++17
(Visual Studio 2022 no Windows, Xcode no macOS, GCC/Clang + libs de desenvolvimento do JUCE no Linux).

```
cd VozPro
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

O JUCE é baixado automaticamente. O VST3 é copiado para a pasta padrão de plugins
(`COPY_PLUGIN_AFTER_BUILD`). Também é gerado um app Standalone para testar sem DAW.

Observação: o formato VST2 foi descontinuado e não pode mais ser distribuído; o formato atual é VST3.
