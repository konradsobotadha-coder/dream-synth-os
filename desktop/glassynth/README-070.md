# Dream Synth OS 0.7.0-alpha experimental desktop
Windows: VST3 x64 only. macOS: AUv2 Apple Silicon only. Configure CMake 3.22+ using Visual Studio C++ or Xcode respectively, with pinned JUCE as defined in CMakeLists.txt.
Example: cmake -S . -B build -DJUCE_ROOT=/path/to/JUCE -DDREAM_SYNTH_FORMATS=VST3
macOS: cmake -S . -B build -DJUCE_ROOT=/path/to/JUCE -DDREAM_SYNTH_FORMATS=AU -DCMAKE_OSX_ARCHITECTURES=arm64
Then cmake --build build --config Release; ctest --test-dir build -C Release --output-on-failure.
The source is shared by both formats. The original DAW mode parameter is preserved; the new extended model parameter is appended. The six modes use the same DSP as the BlackBox modules. Named presets are saved in the platform user application data directory. TO DEVICE exports a JSON file; open the standalone USB editor, Import .llp / Dream JSON, select a saved slot, and confirm the write. Existing 0.6.x JSON imports still supported; new models require 0.7.0 modules.
This is source, UNTESTED on native Windows/macOS DAW hosts until the targets compile and the VST3/AU validation jobs run.
