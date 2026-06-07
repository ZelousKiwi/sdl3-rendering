# sdl3-rendering
rendering using sdl_gpu api

# prerequisites
1. ninja build system
2. cmake
3. vulkan sdk

# How to build
1. In the same path with cmakelists.txt, create a folder with name 'build' cd into it
   ```mkdir build``` 
   ```cd build```
2. init cmake with ninja
   ```cmake .. -GNinja```
3. run ninja
   ```ninja```
4. move sdl and winpixeventruntime dlls from requireddlls folder into build folder (Important)
5. run render.exe file
   ```./render.exe```