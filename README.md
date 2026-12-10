# Supervivencia Planetaria

**Estudiante:** Luis Gerardo Ambrocio Montan  
**Matrícula:** S21020233  
**Universidad:** Universidad Veracruzana — Ingeniería Informática  
**Experiencia Educativa:** Graficación por Computadora  
**Docente:** Yuliana Berumen Diaz  

## Descripción
Videojuego 3D interactivo con secuencia cinemática de 92 segundos (`01:32`) desarrollado en lenguaje C con OpenGL y FreeGLUT. El jugador controla a **Xancho** (personaje jerárquico con textura procedural) sobre la superficie seleccionable de los 8 planetas del Sistema Solar, enfrentándose al **Villano Reptiliano** (modelo facial Fase 3 de 80 vértices con relieve en eje Z, normales unitarias, textura procedural y *morphing* de 4 expresiones) a través de 3 niveles de dificultad gestionados mediante Grafo, Pila, Cola, Árbol binario y Lista enlazada.

## Estructura del Repositorio
* `src/` — Código fuente del proyecto (`GC_LGAM_ProyectoFInal.c`).
* `assets/` — Texturas `.bmp` de los 8 planetas del Sistema Solar.
* `doc/` — Documentación final (`DoctoFinalGC_LGAM.pdf`) y diagramas técnicos.
* `build/` — Script de compilación (`compilar.bat`) y ejecutable.

## Dependencias
* Compilador GCC (MinGW-w64 en Windows).
* OpenGL (`opengl32`, `glu32`).
* FreeGLUT (`freeglut`).

## Clonación y Compilación
```bash
git clone [https://github.com/](https://github.com/)<Gerardo6035>/Proyecto-Graficacion.git
cd Proyecto-Graficacion
gcc src/GC_LGAM_ProyectoFInal.c -o build/SupervivenciaPlanetaria.exe -lfreeglut -lopengl32 -lglu32 -lm
