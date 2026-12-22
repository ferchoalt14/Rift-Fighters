RIFT FIGHTERS — Prototipo 01

ABRIR EN QT CREATOR
1. Extraer el ZIP completo.
2. En Qt Creator, abrir RiftFighters/CMakeLists.txt como proyecto.
3. Elegir un kit Desktop de Qt 6 (o Qt 5) con Qt Widgets y CMake.
4. Configurar el proyecto y seleccionar RiftFighters como ejecutable si se muestra una lista.
5. Ejecutar con Ctrl+R. No hace falta copiar los PNG al directorio de compilación.

CONTROLES
JUGAR: abre directamente la arena con Gojo.
W: salto vertical con preparación, subida, punto alto, bajada y aterrizaje.
S (mantener): agacharse; al soltar, volver a la posición inicial.
Click izquierdo: animación de golpe, sin objetivo ni daño en este prototipo.
ESC: regresar al menú.
No hay desplazamiento horizontal ni selección de personaje por ahora.
Las acciones se completan antes de iniciar otra; no se golpea en el aire.

ARCHIVOS
main.cpp: inicializa QApplication y la ventana.
gamewindow.h/.cpp: menú, arena, recursos, dibujo, temporizador y controles.
gojoanimation.h/.cpp: estados, frames, tiempos, salto y gravedad.
sprites.qrc: registra los ocho sprites de animación en los recursos de Qt.
sprites/Gojo/gojoInicio.png: conservado sin utilizar, reservado para selección.
tests/animation_test.cpp: pruebas automatizadas de la lógica de animaciones.

AJUSTES
En gojoanimation.cpp: prepDuration, landingDuration, crouchTransition,
punchDuration, jumpVelocity y gravity controlan las animaciones.
En gamewindow.cpp: spriteScale, floorY y playerX cambian tamaño y posición.
Los PNG originales no se modificaron. El recorte de transparencias y la
alineación por los pies se realizan en memoria durante la carga/dibujo.

VERIFICACIÓN
Se ejecutaron las pruebas de animación con g++ y C++17 correctamente.
La compilación de la interfaz y su ejecución visual requieren un kit Qt
Widgets; el entorno donde se preparó este ZIP no dispone de sus headers ni
archivos CMake de desarrollo. El proyecto no contiene un EXE precompilado.
