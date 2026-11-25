# Gato 3D — Cómo compilar

Proyecto integrador · C++17 + raylib 6.0 · Ingeniería en Computación Inteligente, UAA.

El mismo código compila de cuatro formas:

| Forma | Sistema | Compilador | Resultado |
|---|---|---|---|
| A. VS Code | Kubuntu / Linux | g++ del sistema | `gato3d` |
| B. Dev-C++ 6.3 | Windows | TDM-GCC 9.2 (incluido en Dev-C++) | `Gato3D.exe` |
| C. VS Code | Windows | el mismo TDM-GCC 9.2 de Dev-C++ | `Gato3D.exe` |
| D. Dev-C++ 6.3 con Wine | Kubuntu / Linux | TDM-GCC 9.2 | `Gato3D.exe` (experimental) |

## Carpetas

```
gato3d/
  src/                    código del juego (.cpp y .h)
  raylib/include/         raylib.h, raymath.h, rlgl.h
  raylib/linux/lib/       libraylib.a armada en Linux
  raylib/windows/lib/     libraylib.a armada con TDM-GCC (Dev-C++)
  compilar.sh             compila en Linux
  compilar.bat            compila en Windows (cmd, PowerShell o VS Code)
  armar_raylib.sh         arma raylib 6.0 en Linux (una sola vez)
  armar_raylib_windows.bat  arma raylib 6.0 en Windows (una sola vez)
  Gato3D.dev              proyecto de Dev-C++
  .vscode/                tareas de VS Code (Ctrl+Shift+B compila)
```

**"Armar raylib"** = compilar la librería raylib una sola vez con el mismo compilador que usará el juego. Así se evitan errores de librerías que "no encajan". Cada librería armada (`libraylib.a`) se sube al repositorio y ya no hay que repetirlo.

---

## A. Kubuntu + VS Code

1. Instala VS Code y la extensión **C/C++** de Microsoft.
2. Abre la carpeta `gato3d` en VS Code (Archivo → Abrir carpeta).
3. Abre la terminal integrada (Ctrl+ñ o Terminal → Nueva terminal) y corre una sola vez:
   ```bash
   chmod +x compilar.sh armar_raylib.sh
   ./armar_raylib.sh
   ```
   Pide tu contraseña (instala dependencias), descarga raylib 6.0 y la compila (~1 min).
4. Para compilar: **Ctrl+Shift+B**, o en la terminal:
   ```bash
   ./compilar.sh correr
   ```

Comando completo que usa el script:
```bash
g++ src/*.cpp -o gato3d -O2 -std=c++17 -Wall -I raylib/include -L raylib/linux/lib \
    -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
```

## B. Windows + Dev-C++ 6.3

### B1. Armar raylib (una sola vez, solo una persona)
1. Descarga el **código fuente** de raylib 6.0: en `https://github.com/raysan5/raylib/releases/tag/6.0` baja **Source code (zip)**.
2. Descomprímelo dentro de `gato3d\terceros\` y renombra la carpeta a `raylib-6.0`, de modo que exista `gato3d\terceros\raylib-6.0\src\raylib.h`.
3. Doble clic a `armar_raylib_windows.bat` (o córrelo desde cmd). Tarda 1 o 2 minutos.
4. Sube al repositorio el archivo nuevo `raylib\windows\lib\libraylib.a` (y los `.h` de `raylib\include` si cambiaron).

### B2. Crear el proyecto de Dev-C++ (una sola vez; después solo se abre `Gato3D.dev`)
1. **Archivo → Nuevo → Proyecto…** → pestaña *Basic* → **Empty Project** → marca **Proyecto C++** → nombre `Gato3D` → Aceptar. Guarda `Gato3D.dev` **en la carpeta `gato3d`** (junto a `compilar.bat`).
2. **Proyecto → Añadir al proyecto…** → elige `src\main.cpp` (y después todos los `.cpp` de `src`).
3. **Proyecto → Opciones del proyecto** (Ctrl+H):
   - **General → Tipo:** `Win32 GUI` (evita la ventana negra de consola).
   - **Compilador → Conjunto de compiladores:** `TDM-GCC 9.2.0 64-bit Release`.
   - **Parámetros → Compilador C++:** `-std=c++17 -O2`
   - **Parámetros → Enlazador (Linker):** `-lraylib -lopengl32 -lgdi32 -lwinmm -static`
   - **Directorios → Directorios de inclusión:** *escribe* `raylib\include` y pulsa Añadir.
   - **Directorios → Directorios de bibliotecas:** *escribe* `raylib\windows\lib` y pulsa Añadir.
     (Escríbelas a mano, sin el botón de buscar, para que queden como rutas relativas y funcionen en cualquier PC.)
   - **Construir / Salida:** nombre del ejecutable `Gato3D.exe`.
4. **Ejecutar → Compilar y ejecutar** (F11).
5. **Archivo → Guardar todo** y sube `Gato3D.dev` al repositorio.

## C. Windows + VS Code

Usa el compilador que ya trae Dev-C++, así que primero haz B1 (o baja la `libraylib.a` del repositorio).

1. Instala VS Code y la extensión **C/C++**.
2. Abre la carpeta `gato3d`.
3. **Ctrl+Shift+B** compila. En la terminal (PowerShell):
   ```powershell
   .\compilar.bat correr
   ```

Comando completo que usa el script (B y C generan el mismo .exe):
```bat
g++ src\main.cpp (y los demás .cpp) -o Gato3D.exe -O2 -std=c++17 -Wall -I raylib\include ^
    -L raylib\windows\lib -lraylib -lopengl32 -lgdi32 -lwinmm -static -mwindows
```
`-static` mete todo dentro del .exe (no pide DLLs) y `-mwindows` quita la consola negra.

## D. Dev-C++ en Kubuntu con Wine (experimental)

Dev-C++ es un programa solo de Windows; en Linux funciona a través de **Wine**.
1. `sudo apt install wine`
2. Descarga `Embarcadero_Dev-Cpp_6.3_TDM-GCC_9.2_Setup.exe` (GitHub de Embarcadero/Dev-Cpp, release v6.3) e instálalo con `wine Embarcadero_Dev-Cpp_6.3_TDM-GCC_9.2_Setup.exe`.
3. Ábrelo desde el menú de aplicaciones (sección Wine) y abre `Gato3D.dev`.
4. Usa la `libraylib.a` de Windows del repositorio (la de B1). Compila con F11; el `.exe` se abre con Wine.

---

## Verificar que todo funciona

Al abrir el programa de prueba debe verse:
- Ventana de 1280×720 (más chica si la pantalla es pequeña) con fondo azul marino.
- 26 cubitos en 3 pisos (amarillo, verde, azul) girando, y la casilla 14 solo como contorno gris.
- Texto: `raylib 6.0`, el compilador (`g++ 9.2.0` en Dev-C++), el sistema, `Audio: OK` y `Guardar archivos junto al programa: OK`.
- Unos 60 FPS arriba a la derecha.
- F12 guarda una captura junto al programa (sirve para el Word). ESC cierra.

Prueba final del .exe: copia **solo** `Gato3D.exe` a una USB y ábrelo en otra PC con Windows que no tenga Dev-C++. Si abre igual, el .exe estático funciona.

## Problemas comunes

| Mensaje | Causa | Arreglo |
|---|---|---|
| `raylib.h: No such file or directory` | Falta la ruta de include | Revisa `raylib\include` en Directorios |
| `cannot find -lraylib` | No está `libraylib.a` | Corre el script de armar raylib (B1 o paso 3 de A) |
| `undefined reference to ...` con nombres de raylib | La librería se armó con otro compilador | Vuelve a armarla con el compilador de esa PC |
| Acentos raros en los comentarios | El archivo se guardó sin UTF-8 | En VS Code: "Volver a abrir con codificación" → UTF-8 |
| Windows dice "Windows protegió su PC" | SmartScreen con .exe nuevos | "Más información" → "Ejecutar de todas formas" |

---

## Pruebas del motor (sin raylib)

`pruebas/probar_motor.cpp` revisa solo que las reglas estén bien: que las 24 líneas
ganen, que las que no son del profe no ganen, que la 14 esté bloqueada y que el
empate salga con 26 casillas llenas. Debe terminar con `TODO BIEN`.

Linux:
```bash
g++ -std=c++17 -Wall pruebas/probar_motor.cpp src/tablero.cpp -o probar_motor && ./probar_motor
```
Windows (cmd, con el g++ de Dev-C++ en el PATH):
```bat
g++ -std=c++17 -Wall pruebas\probar_motor.cpp src\tablero.cpp -o probar_motor.exe && probar_motor.exe
```
