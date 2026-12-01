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
  assets/                 DejaVuSans.ttf (letras con acentos), MaShanZheng.ttf (título de pincel, licencia OFL)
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
1. Doble clic a `armar_raylib_windows.bat`. Descarga raylib 6.0 solo (necesita internet), la compila (1 o 2 minutos) y al final dice **LISTO**.
   - Si no puede descargar, el mismo script explica cómo hacerlo a mano.
2. Sube al repositorio el archivo nuevo `raylib\windows\lib\libraylib.a`.

### B2. Abrir el proyecto en Dev-C++
El proyecto ya viene hecho: **`Gato3D.dev`** (en la carpeta principal, junto a `compilar.bat`).
1. Doble clic a `Gato3D.dev` (o en Dev-C++: **Archivo → Abrir** → `Gato3D.dev`).
2. **Ejecutar → Compilar y ejecutar** (F11).

Lo que ya trae configurado (por si hay que revisarlo en **Proyecto → Opciones del proyecto**, Ctrl+H):
- **General → Tipo:** `Win32 GUI` (sin ventana negra de consola).
- **Compilador → Conjunto de compiladores:** `TDM-GCC 9.2.0 64-bit Release`.
- **Parámetros → Compilador C++:** `-std=c++17 -O2 -Wall`
- **Parámetros → Enlazador:** `-lraylib -lopengl32 -lgdi32 -lwinmm -static`
- **Directorios:** inclusión `raylib\include` y bibliotecas `raylib\windows\lib` (rutas relativas).
- **Construir / Salida:** `Gato3D.exe`.

**Regla del equipo:** cada vez que se agrega un `.cpp` nuevo en `src`, también se agrega a `Gato3D.dev`
(Claude lo hace al subir código). Así Dev-C++, VS Code y Linux compilan exactamente los mismos archivos.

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

Al abrir el juego debe verse:
- Animación de entrada: "GATO 3D" (letra de pincel) aparece al centro y sube; luego aparecen los botones. Fondo con marco chino, bambú, pandas y faroles.
- Menú: **1) Jugador contra jugador, 2) Jugador contra máquina, 3) Salir, 4) Estadísticas, 5) Reglas** (clic o teclas 1-5). Los acentos deben verse bien.
- Reglas: dos páginas (flechas o pestañas): cómo se juega y las 24 formas de ganar dibujadas.
- En la partida: fondo con bambú, montañas, sol y faroles. **D** oculta los datos (queda solo el tablero y el turno).
- Con 2 sale el submenú **Fácil / Medio / Difícil / Imposible**. La máquina siempre es X (negras) y tú O (blancas). En **Imposible** no hay moneda: siempre abre la máquina (plan de Luis) y siempre gana.
- Luego gira una **moneda** que dice quién abre (Enter o clic para empezar).
- Tres tableros de madera en escalera. Al terminar, panel arriba a la derecha con el resultado, la línea ganadora en dorado y botones **Otra vez (R)** y **Menú (M)**.
- Teclas en la partida: N = números de casilla, ESC = regresar al menú, F12 = captura (sirve para el Word).

**Importante para el .exe:** junto a `Gato3D.exe` debe ir la carpeta `assets` (con `DejaVuSans.ttf` y `MaShanZheng.ttf`). Si falta, el juego abre igual pero sin acentos ni letra de pincel.
Prueba final: copia `Gato3D.exe` + `assets/` a una USB y ábrelo en otra PC con Windows que no tenga Dev-C++.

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

## Pruebas de la IA (los 3 bots)

`pruebas/probar_ia.cpp` revisa que los bots ganen y bloqueen, que el Imposible
juegue perfecto (las aperturas que pierden deben ser 2, 4, 10, 18, 24 y 26) y pone
a los bots a jugar torneos entre ellos. Tarda unos 15 segundos y debe terminar con `TODO BIEN`.

Linux:
```bash
g++ -std=c++17 -O2 -Wall pruebas/probar_ia.cpp src/ia.cpp src/tablero.cpp -o probar_ia && ./probar_ia
```
Windows (cmd, con el g++ de Dev-C++ en el PATH):
```bat
g++ -std=c++17 -O2 -Wall pruebas\probar_ia.cpp src\ia.cpp src\tablero.cpp -o probar_ia.exe && probar_ia.exe
```

## Prueba del nivel Imposible (plan de Luis)

Revisa todas las partidas posibles contra el Imposible y confirma que la máquina las gana todas:

```
g++ -O2 -std=c++17 pruebas/probar_luis.cpp src/tablero.cpp src/ia.cpp src/ia_luis.cpp -I src -o probar_luis
./probar_luis
```
