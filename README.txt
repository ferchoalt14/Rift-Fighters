RIFT FIGHTERS - Prototipo 04

Abrir CMakeLists.txt en Qt Creator con Qt 6 (o Qt 5) y compilador C++17.
Extraer en una carpeta nueva; no mezclar con versiones previas.
JUGAR abre el selector de los 13 escenarios. ESC vuelve al selector y luego al menu.
El juego se compila por defecto; las pruebas son opcionales.

CONTROLES
A/D: retroceder/avanzar. W: saltar. S: agacharse.
Q: mantener guardia. Clic izquierdo: golpe normal. Clic derecho: patada.
E: Rojo. R: Azul. F: Hollow Purple (tambien boton en pantalla).
T: probar caida. H: probar reaccion normal. ESC: selector de mapas.

HABILIDADES
Rojo y Azul: 4 frames de preparacion, proyectil e impacto simulado.
Hollow Purple: 12 frames de preparacion y lanzamiento (2.37 s en total),
3 sprites del proyectil, crecimiento, estela, resplandor y onda al llegar al
limite del escenario. La camara acompana temporalmente su avance.
No hay enemigos, dano, hitboxes ni barra de ultimate todavia. La ultimate
se puede volver a usar cuando termina su proyectil; no consume energia.

ARQUITECTURA
character.h/.cpp: clase abstracta Character, estados, movimiento, salto,
gravedad, acciones comunes, reacciones y limites del escenario.
gojoanimation.h/.cpp: GojoAnimation hereda Character, implementa habilidades
y sus frames especificos. Las clases futuras pueden implementar special1,
special2, ultimate, stepAbility y abilityFrame y sobreescribir frame si necesitan
una secuencia distinta. La interfaz aun instancia solo a Gojo; el roster y
el renderizador generico para otros personajes son una etapa futura.
ability.h: AbilitySpec y Projectile, efectos Attract/Repel y una funcion de
velocidad para futuros objetivos. Por ahora no se aplican a ningun enemigo.
stage.h: catalogo de 13 escenarios, dimensiones y posicion de piso ajustable.
gamewindow.h/.cpp: interfaz, selector, camara y renderizado de sprites.
sprites.qrc: recursos PNG/JPG integrados en el ejecutable.

ARTE
Todos los PNG de Gojo y los efectos tienen canal alfa. Se elimino el fondo
negro de los sprites opacos, protegiendo los detalles oscuros del traje.
No se cambiaron los JPG de mapas; ambos paneles se muestran en su totalidad
al recorrer la arena, escalados a la misma altura sin estirar ni recortar.
Los nombres luginicaA.jpg y lugunicaA.jpg corresponden a las partes A y B.
El suelo se ajusta por mapa con groundFraction. Las uniones dependen del
arte de origen; se conservan sin retocar. gojoInicio.png queda reservado
para seleccion de personaje. No se incluyen copias antiguas ni .git ni build.

PRUEBAS OPCIONALES (sin Qt)
cmake -S . -B build-logic -DRIFT_BUILD_GAME=OFF -DRIFT_BUILD_TESTS=ON
cmake --build build-logic
ctest --test-dir build-logic --output-on-failure

Verificado con GCC C++17, CMake, CTest y sanitizadores ASan/UBSan.
Validados recursos, nombres, dimensiones y limites de los 13 escenarios.
La compilacion grafica Qt/MinGW no se pudo ejecutar aqui: falta el SDK Qt.
El aspecto de las uniones y la altura del suelo se deben comprobar en Qt Creator.
