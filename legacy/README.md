# Original version (version 1)

This folder holds the original single-file version of Banglar Dhankhet,
written for the fixed-function OpenGL pipeline with GLUT. It is kept
unchanged for reference and still builds:

```bash
cd legacy
make        # needs freeglut (Linux: sudo apt install freeglut3-dev)
./dhankhet
```

or from the project root with CMake:
`cmake -S . -B build -DDHANKHET_BUILD_LEGACY=ON && cmake --build build --target dhankhet_legacy`.

Version 2 in `src/` reproduces the same scene and controls on a modern
shader-based renderer and is where all new work happens.
