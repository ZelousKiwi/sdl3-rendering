# sdl3-rendering

rendering using sdl_gpu api

  

# prerequisites

1. ninja build system

2. cmake

3. vulkan sdk

  

# How to build

1. In the same path with cmakelists.txt, create a folder with name 'build' cd into it

```bash

mkdir build

cd build
```

2. init cmake with ninja

```bash

cmake .. -GNinja
```

3. run ninja

```bash

ninja
```

4. move sdl and winpixeventruntime dlls from requireddlls folder into build folder (Important)

5. run render.exe file

```bash

./render.exe
```
# demo

wasd to move  
'Q' to toggle pan  
![demo](demo/demo1.gif)  

# Resources and refferences

sdl3 gpu tutorial by nadako (yt)  
sdl3 wiki tutorials https://wiki.libsdl.org/SDL3/Tutorials  