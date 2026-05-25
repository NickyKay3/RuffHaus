# RuffHaus Pedal

RuffHaus Pedal is a JUCE-based VST3 effect plugin.

## Build

Requirements:

- CMake 3.24+
- A C++20 compiler
- VST3 SDK support via JUCE

Configure and build on Windows with Visual Studio 2022:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release --target RuffHausPedal_VST3
```

The first configure step downloads JUCE through `FetchContent`.
