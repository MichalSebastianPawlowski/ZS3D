# Zombie Siege 3D
School project in OpenGL.
## Environment setup:
### IDE setup (skip if you want to use something else, in that case you can also ignore the .cbp file):
1. install CodeBlocks (https://www.codeblocks.org)
### Compiler setup (skip if you already have one):
2. install MSYS2 (https://www.msys2.org)
3. in MSYS2 run command "pacman -S mingw-w64-ucrt-x86_64-toolchain"
4. add "C:\msys64\ucrt64\bin" to PATH (Windows environment variables)
### GLFW and GLAD setup (adjust the process to your IDE):
5. download GLFW source code (https://www.glfw.org)
6. install CMake (https://cmake.org)
7. generate GLFW build file into a new "bin" folder using CMake
8. open the generated .cbp file in CodeBlocks and build it
9. move libglfw3.a from /bin/src to new folder /lib
10. generate GLAD files for OpenGL 4.6 Core (https://glad.dav1d.de)
11. add contents of downloaded "include" folder to GLFW /include folder
