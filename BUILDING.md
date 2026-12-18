# Building Tezcatlipoca

Tezcatlipoca 0.3.0 is a C++20/JUCE project. The repository includes its Signalsmith dependencies and the UI assets; JUCE is a separate checkout. The release builds use JUCE 9.0.1 at commit `078b1cd6110e974698dbb4c7e5151d16b08dde9b`. CMake 3.22 or newer and Git are required on all platforms.

Run the commands below from the root of a Tezcatlipoca checkout. First, obtain the same JUCE revision used for the release:

```sh
git clone https://github.com/juce-framework/JUCE.git ../JUCE-9.0.1
git -C ../JUCE-9.0.1 checkout 078b1cd6110e974698dbb4c7e5151d16b08dde9b
```

If you already have that JUCE revision elsewhere, use its absolute path for `JUCE_PATH` in the configure command instead. Do not put the JUCE checkout inside this project's `JUCE` directory: that directory contains Tezcatlipoca's own CMake project.

## macOS

Install Xcode and its command-line tools. To produce universal Apple Silicon and Intel AU and VST3 plug-ins:

```sh
cmake -S JUCE -B JUCE/build-local \
  -DCMAKE_BUILD_TYPE=Release \
  -DJUCE_PATH="$(cd ../JUCE-9.0.1 && pwd)" \
  '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'
cmake --build JUCE/build-local --config Release --target Tezcatlipoca_AU Tezcatlipoca_VST3 --parallel
```

The bundles are written to:

- `JUCE/build-local/Tezcatlipoca_artefacts/Release/AU/Tezcatlipoca.component`
- `JUCE/build-local/Tezcatlipoca_artefacts/Release/VST3/Tezcatlipoca.vst3`

For a local installation, copy the AU bundle to `~/Library/Audio/Plug-Ins/Components/` and the VST3 bundle to `~/Library/Audio/Plug-Ins/VST3/`. These commands build plug-ins only; they do not create the signed, notarised release installer. A local build may require suitable code signing or approval before a host will load it.

## Windows

Install Visual Studio 2022 with the **Desktop development with C++** workload, including the Windows SDK, and install CMake and Git. From PowerShell:

```powershell
$jucePath = (Resolve-Path ../JUCE-9.0.1).Path
cmake -S JUCE -B JUCE/build-local -A x64 "-DJUCE_PATH=$jucePath"
cmake --build JUCE/build-local --config Release --target Tezcatlipoca_VST3 --parallel
```

The complete VST3 bundle is at `JUCE/build-local/Tezcatlipoca_artefacts/Release/VST3/Tezcatlipoca.vst3`. Copy the entire `.vst3` folder to `C:\Program Files\Common Files\VST3\`; writing there may require administrator permission.

## Linux

Install a C++20 compiler and the JUCE development dependencies. On Ubuntu 24.04, for example:

```sh
sudo apt-get update
sudo apt-get install -y build-essential cmake git \
  libasound2-dev libfreetype6-dev libfontconfig1-dev libgl1-mesa-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxi-dev \
  libxinerama-dev libxrandr-dev libxrender-dev

cmake -S JUCE -B JUCE/build-local \
  -DCMAKE_BUILD_TYPE=Release \
  -DJUCE_PATH="$(cd ../JUCE-9.0.1 && pwd)"
cmake --build JUCE/build-local --target Tezcatlipoca_VST3 --parallel
```

The complete VST3 bundle is at `JUCE/build-local/Tezcatlipoca_artefacts/Release/VST3/Tezcatlipoca.vst3`. Copy the entire `.vst3` directory to `~/.vst3/`, creating that directory if necessary.

## Tests

After configuring, build the test executables and run CTest. On macOS and Linux:

```sh
cmake --build JUCE/build-local --config Release --target \
  tez_crossfade_test tez_granular_test tez_processor_test tez_stretch_test --parallel
ctest --test-dir JUCE/build-local -C Release --output-on-failure
```

On Windows PowerShell:

```powershell
cmake --build JUCE/build-local --config Release --target tez_crossfade_test tez_granular_test tez_processor_test tez_stretch_test --parallel
ctest --test-dir JUCE/build-local -C Release --output-on-failure
```

The processor test creates GUI components and needs a working graphical session. On headless Linux, use Xvfb with a window manager such as Openbox. The Windows processor test is currently being investigated after a crash on the GitHub Actions runner.
