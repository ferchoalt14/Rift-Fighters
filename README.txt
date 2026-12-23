RIFT FIGHTERS - P08 HUD Y REM

Abrir el unico CMakeLists.txt de la raiz en Qt Creator. Target conservado: RiftFighters_Zuko06.
Para actualizar por encima, cerrar Qt Creator, extraer el ZIP en la carpeta que contiene RiftFighters y aceptar reemplazar los archivos. Eliminar la carpeta build y las configuraciones antiguas de Qt Creator si se ejecuta otra version; el ZIP no puede borrar archivos viejos que ya existan. La ventana debe decir Rift Fighters - P08 HUD y Rem.

Seleccion: Gojo, Zuko, Rem. Elegir rival (distinto del jugador) y escenario. Rival de entrenamiento sin IA. Rem: A/D/W unicamente; sus acciones de combate y reacciones graficas exclusivas estan pendientes. Rem puede recibir danio y desplazamiento como rival, mostrando pose provisional.

HUD: 18 PNG originales adaptados a sus cavidades, con relleno recortado horizontalmente e interpolacion suave. P1 y rival: nombres sin reflejar, rellenos en sentidos opuestos. Vida maxima provisional: 1000; energia maxima: 100. Los golpes reales reducen la vida del rival. Los botones de simulacion P1 HP +/-100 permiten probar incluso cero sin terminar la ronda; P1 y RIVAL ULT +/-25 modifican energia independientemente. N reinicia vida, energia, posiciones y efectos. La energia todavia no se genera ni consume automaticamente; F sigue libre para Gojo y Zuko. Burn, cooldowns y stacks pendientes. Los valores siguen en combatdata.h; el dibujo de barras en hud.cpp; Rem hereda de Character.

Pruebas: cmake -S . -B build-tests -DRIFT_BUILD_GAME=OFF -DRIFT_BUILD_TESTS=ON; cmake --build build-tests; ctest --test-dir build-tests --output-on-failure. Las tres pruebas de logica pasaron. El SDK de Qt no esta disponible en el entorno de generacion, por lo que queda pendiente compilar y probar la interfaz Qt/MinGW.
