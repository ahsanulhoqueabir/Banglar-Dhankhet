# Building Banglar Dhankhet

The project uses CMake. The first configure downloads GLFW, GLM and Dear
ImGui from GitHub, so it needs an internet connection once. GLAD and the stb
headers are already in `external/`.

Requirements on every platform:

- A C++17 compiler (Visual Studio 2019 or newer, GCC 9+, Clang 10+)
- CMake 3.20 or newer
- Git (used by CMake to download the libraries)
- A graphics card and driver that support OpenGL 3.3

## Windows: Visual Studio

1. Install Visual Studio 2022 Community with the **Desktop development with C++** workload. It includes CMake.
2. Open **Developer PowerShell for VS 2022** in the project folder and run:

   ```powershell
   cmake -S . -B build
   cmake --build build --config Release
   .\build\Release\dhankhet.exe
   ```

   You can also open the folder in Visual Studio (File > Open > Folder) and pick the `dhankhet` target.

## Windows: MSYS2 / MinGW-w64

1. Install [MSYS2](https://www.msys2.org/), open the **MSYS2 UCRT64** shell and install the tools:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake \
       mingw-w64-ucrt-x86_64-ninja git
   ```

2. Build and run:

   ```bash
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ./build/dhankhet.exe
   ```

   The MinGW build links the runtime statically, so `dhankhet.exe` runs without extra DLLs.

## Linux (Ubuntu / Debian)

```bash
sudo apt install build-essential cmake git ninja-build \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
    libgl-dev libwayland-dev wayland-protocols libxkbcommon-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/dhankhet
```

Fedora: `sudo dnf install gcc-c++ cmake git ninja-build libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel wayland-devel wayland-protocols-devel libxkbcommon-devel`.

## macOS

Install the Xcode command line tools and CMake (for example with Homebrew: `brew install cmake`), then:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/dhankhet
```

macOS supports OpenGL up to 4.1, which is enough. Apple has deprecated OpenGL but it still works.

## CMake presets

`CMakePresets.json` defines `release` and `debug` presets:

```bash
cmake --preset release
cmake --build --preset release
```

## Building the original version

The original single-file version needs freeglut. Either use its Makefile in
`legacy/`, or ask CMake to build it alongside the new one:

```bash
cmake -S . -B build -DDHANKHET_BUILD_LEGACY=ON
cmake --build build --target dhankhet_legacy
```

## Release package

```bash
cmake --build build --target package
```

This writes `BanglarDhankhet-<version>-<system>.zip` (`.tar.gz` on Linux and macOS) containing the program, `shaders/`, `assets/`, the README and the docs. Unpack it anywhere and run `dhankhet`. The GitHub workflow in `.github/workflows/build.yml` builds, tests and packages on Linux and Windows for every push and pull request.

## Tests

The movement, collision and sound-synthesis checks run without a window:

```bash
cmake -S . -B build -DDHANKHET_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Troubleshooting

| Problem | Fix |
|---------|-----|
| "Could not open an OpenGL 3.3 window" | Update the graphics driver. On very old laptops, select the dedicated GPU. |
| "Could not read shader files" | Run the program from the build folder, or keep `shaders/` and `assets/` next to the executable. |
| CMake cannot download GLFW, GLM, ImGui or miniaudio | Check the internet connection and that Git is installed and on the PATH. |
| No sound | The program prints "No audio device found" and runs silently. Check the system's output device, and that the volume in the `Esc` menu is not at zero. On Linux, ALSA or PulseAudio messages in the terminal are harmless. |
| Low frame rate | Open the `Esc` menu and turn off "Glow and colour grading", "Shadows" and "Reflections in the water" (each draws the scene an extra time). |
| The mouse pointer is visible while walking | Click inside the window to look around again (the pointer is freed when the window loses focus). |
| Linux: "Failed to find wayland-scanner" | Install `libwayland-dev wayland-protocols libxkbcommon-dev`, or configure with `-DGLFW_BUILD_WAYLAND=OFF` for an X11-only build. |
