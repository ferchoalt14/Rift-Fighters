IMPORTANTE: INSTALACION LIMPIA

1. Cerrar el proyecto anterior en Qt Creator.
2. Extraer el ZIP en una ubicacion nueva, sin copiar sobre RiftFighters ni dentro de sprites, scenarios o tests.
3. Abrir unicamente RiftFighters_P06_Limpio/CMakeLists.txt. Seleccionar el kit Qt y una carpeta de build nueva (por ejemplo build-P06-Limpio).
4. Compilar Ctrl+B. En Run Settings, seleccionar RiftFighters_Zuko06 y ejecutar Ctrl+R. La ventana debe decir Rift Fighters - P06.2 Limpio.
5. Si aparece No executable specified, comprobar primero que la compilacion haya terminado bien y elegir el target de ejecucion indicado.

Este paquete contiene una raiz, 128 sprites de Gojo/Zuko, 13 panoramas y dos archivos de pruebas. Las partes A/B originales siguen en los ZIP anteriores; no se usan en esta version del juego. No contiene builds ni configuraciones antiguas.

RIFT FIGHTERS — PROTOTIPO 06.2 LIMPIO

Extraer en una carpeta nueva y abrir el CMakeLists.txt en Qt Creator (Qt 6/Qt 5, C++17). Compilar con Ctrl+B y ejecutar el target RiftFighters_Zuko06 con Ctrl+R. La ventana dice Rift Fighters - P06.2 Limpio.

JUGAR -> personaje -> mapa. Se mantienen los 13 mapas panoramicos.
A/D movimiento, W salto, S agacharse, Q guardia, clic izquierdo golpe, clic derecho patada, E/R especiales, F ultimate, T caida, H reaccion. Con Zuko: V victoria, B derrota. Los botones de prueba tambien aparecen en pantalla. ESC vuelve a mapas.

Al entrar a la arena: poses de inicio y transicion a idle. Zuko usa sus dos poses de inicio; Gojo usa gojoInicio. Victoria y derrota de Zuko vuelven a idle tras 2.6 s para poder repetir pruebas. La ultimate usa 7 frames, DragonBeam con origen fijo en la boca del dragon durante el lanzamiento, extension de 0.55 s, explosion visual en el extremo y desvanecimiento. Todavia sin enemigos ni hitboxes. La explosion simula el contacto, no produce dano.

Se mantienen las clases Character, GojoAnimation y Zuko. Se reutilizan los estados comunes de reaccion, vuelo, caida, recuperacion, introduccion y resultado. No se implementan aun vida, dano, burn, recargas, stacks ni medidor ultimate.

Pruebas sin Qt: cmake -S . -B build-test -DRIFT_BUILD_GAME=OFF -DRIFT_BUILD_TESTS=ON; cmake --build build-test; ctest --test-dir build-test --output-on-failure. Las pruebas son opcionales y no se compilan por defecto.
