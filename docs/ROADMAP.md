# Hoja de ruta

✅ visto en una PS Vita · 🖥️ comprobado solo en PC (el juego traducido en Windows, o el VPK en el emulador Vita3K) · ⬜ sin probar o sin hacer

## Hitos
| Hito | Estado |
|---|---|
| 1. Juego traducido, corre en el PC | 🖥️ salvo terminar un combate |
| 2. Archivos originales de Steam, sin convertir en el PC | ✅ la Vita prepara las texturas sola, una vez |
| 3. Arranca en la Vita: título, menús, MODS, botones, letras | ✅ |
| 4. Primer combate en la Vita | ✅ se ve; 🖥️ terminarlo (derrota); ⬜ terminarlo en la Vita |
| 5. 60 fps en combate en reposo | ✅ 60 con el cursor quieto en el mapa (v65) |
| 6. Moviendo el cursor | ✅ 30 fijos con la lógica a 60 cuando no se sostienen 50 (v65); ⬜ 60 |
| 7. Ataques, enemigos, muertes y final de combate | 🖥️ completo en el PC; ✅ turnos enemigos y heridos en la Vita (hasta la ronda 5); ✅ fuga de memoria arreglada (v68); ⬜ terminar el combate |
| 8. Sonido escuchado, guardar en la consola, idiomas, tiendas, jefes | ⬜ |

**Corregido en la v39 (estaba desde la v29)**: al mover el cursor, alguna casilla salia con la mitad de abajo negra, solo en la Vita. Cada casilla es un dibujo con dos piezas encimadas (pared y tapa) y `grupo()` les daba la misma profundidad; ahora cada pieza lleva la suya (`zk`). ✅ 6 capturas sin fallo en las mismas casillas.

**Corregido en la v40 (visto en el PC con la calma de la v39; seguramente estaba desde que existe la calma del terreno)**: con la calma, al moverse una unidad desaparecían una o dos casillas a su lado. `terrain Step_0` rellena sin ordenar la lista de dibujo y otro objeto la ordena; lo que por casualidad ya estaba en su sitio no se repetía. En el PC: 69 fotogramas de una partida con cursor, movimientos y acciones, 0 con la lista distinta. ✅ En la consola, casillas completas en las capturas de la v40; ⬜ falta repetir alli el caso exacto (una unidad moviendose).

Las secciones 1 a 5 son de antes de la primera prueba en consola; lo visto en la Vita está en las del final.

## 1. Código del juego
- 🖥️ Traducir el `.exe` a C: 14 440 funciones y 9,5 millones de instrucciones; 77 sin traducir (0,0008 %), ninguna encontrada al jugar.
- 🖥️ El juego traducido arranca, muestra logos y título, carga una partida, abre el mapa y el equipo, y entra en un combate con diálogos, turnos y movimiento. Partida más larga: 5 700 fotogramas seguidos sin fallos.
- 🖥️ Partida nueva: elección de ranura e introducción.
- ⬜ Terminar un combate, tiendas, jefes, final. ⬜ Idiomas distintos del inglés.

## 2. Datos originales, sin convertir en el PC
- 🖥️ `data.win` virtual: el motor lee 2,2 MiB en lugar de 983. El combate de arriba se jugó así.
- 🖥️ Losetas de textura sin pérdida: 216 203 264 píxeles comparados, 0 distintos.
- 🖥️ Corte de triángulos por loseta: 800 000 puntos, 0 fallos.
- 🖥️ Los 8 shaders y los 157 sonidos se encuentran en `data.win`.
- 🖥️ El VPK prepara la caché él solo con los archivos originales: 115 MiB (14 s en Vita3K; en la consola tardará más). ⬜ Tiempo real.

## 3. Capa de la Vita
- 🖥️ Compila entera; las 253 funciones de Windows que pide el juego tienen sustituto.
- 🖥️ Imagen: Direct3D 11 → vitaGL, atlas de 4096×4096. Logos, título, carga y combate iguales que en Windows.
- 🖥️ Sonido: el mezclador recibe los sonidos y no se queda sin datos (~35 µs por bloque de 11,6 ms). ⬜ Oírlo: nadie lo ha escuchado todavía.
- 🖥️ Cargar una partida de PC copiada a `home/`. ⬜ Botones reales, pantalla táctil como ratón, guardar.
- 🖥️ Menú MODS como en Valdis Story (visto en Vita3K): toque de SELECT, juego en pausa, FPS, letra, panel trasero; TRUCOS (SELECT + L + R) con el contador. ⬜ En la consola.
- 🖥️ Botones de PlayStation: el mando se presenta como DualShock 4 y el juego usa sus propios dibujos (visto en el arnés del PC).
- ⬜ 4 letras del sistema (scePvf): compilan; la colocación se probó con recuadros en Vita3K. El dibujo de las letras NO se ha visto (el emulador no tiene las fuentes de la Vita).
- ⬜ Del menú de Valdis faltan: idioma y trucos de juego.
- ⬜ FALLO abierto (Vita3K): en algunas ejecuciones sale un cuadro azul oscuro a la derecha del botón del título, junto al cursor, y se queda toda la partida (azul como el fondo del primer logo). Causa sin encontrar; mirar si pasa en la consola.
- 🖥️ Guardar al volver al mapa y volver a cargar, comprobado en PC.
- 🖥️ Letras: las 15 del paquete común se dibujan bien sobre las páginas de letras del juego. ⬜ Verlas en la Vita. ⬜ Las letras del sistema de la Vita (scePvf) no están.

## 4. VPK
- 🖥️ VPK personal de 30 MiB: se instala y arranca en Vita3K, carga una partida y llega al combate.
- Memoria: código 77 MiB; el heap del juego usa 17 MiB dentro del hueco del `.exe`; atlas de texturas 64 MiB de VRAM. ⬜ Medir en la consola.

**Reglas nuevas de VitaComun (28-12)**: guias 35 y 36 (en GitHub, `Botarguirix/VitaComun4Claude`; la copia local va atrasada). Cada release lleva
la herramienta para que cada persona haga su VPK personal (adjunta) y el README lo explica. Aqui **no puede haber VPK publico** (lleva codigo
traducido del juego): solo la herramienta, y se dice en las notas.
- 🖥️ Herramienta de un solo paso: `python tools/vpk_personal.py "<carpeta del juego>"` (comprueba SHA-256, traduce, compila en `build/personal/`,
  `--imagenes` para la LiveArea, dice que lleva el VPK). Ejecutada entera desde cero el 28-12: VPK de 27 MiB en 137 min (4 procesos).
  ⬜ Ese VPK no se ha instalado en una Vita.
- ✅ Adjunta al release v0.0.3 (zip con la herramienta y el codigo, sin VPK) y explicada en el README.

## Rendimiento: el riesgo principal
Medido **en el emulador**, que no equivale a una Vita:
- 🖥️ Título y menús: 60 FPS.
- 🖥️ Combate: **unos 13 a 24 dibujos por segundo**, `[CPU-bound]`. Cada paso de lógica cuesta ~17 ms (`terrain`, `unit`) y las pantallas con mucho texto, ~30 ms por dibujo (`draw_highlight_text_script`). La parte gráfica gasta menos de 5 ms.
- 🖥️ `string_char_at` nativa: 5,7 millones de respuestas iguales a las del motor; ahorra ~10 % en la línea más cara.
- 🖥️ Perfil en el PC (22-12): muy repartido, sin una función que domine; pesan la memoria del motor (liberar valores), las búsquedas de variables y el texto con resaltado.
- 🖥️ Cerrojos del motor nativos (`cerrojos.c`): mismo resultado, ganancia **sin medir** (con el PC ocupado, Vita3K varió más que el cambio).
- ⬜ Medir en una Vita y, con esos datos, pasar a código nativo lo más caro del texto y del terreno.

## 5. Primera prueba en la consola
1. ⬜ Arranque y preparación de texturas.
2. ⬜ Título y menús: imagen, letras, mando.
3. ⬜ Combate: FPS a 444 y 500 MHz, RAM (< 381 MiB) y VRAM (< 112 MiB).
4. ⬜ Sonido y música; menos de 1 ms por fotograma.
5. ⬜ Guardar, cerrar y volver a cargar.

## Diferencias conocidas con el original
- **Sin Steam**: no hay logros. El juego se cierra si Steam no responde, así que se le contesta que está iniciado pero sin estadísticas (`tools/comun/sin_steam.c`).
- El teclado del PC no se usa; se juega con mando o tocando la pantalla.

## Primera prueba en consola (22-12-2026): sin terminar
El juego **no se ha ejecutado todavía en una Vita**. Lo que pasó al instalar con vita-agent:
- ✅ Copiados `options.ini`, `steam_api.dll`, `music_doro_boss.ogg` y `fae_tactics.exe` a `ux0:data/faetactics/`; la consola tiene `libshacccg.suprx`.
- ⬜ `app install` del VPK real falla con código -4; con un ejecutable mínimo sí instala (la burbuja quedó así).
- ⬜ Copiar `data.win` y el `eboot.bin` real se rechaza (-4, política de archivos) sin permiso de escritura aprobado en la consola.

Para retomar, sin permisos del agente: en VitaShell instalar `ux0:data/faetactics/fae.vpk` y copiar `data.win` por USB o FTP.
- 🖥️ Combate largo en el arnés del PC: 33 rondas, unos 84 000 fotogramas, sin fallos y memoria del juego estable (7,9 MiB). ⬜ Terminar un combate (ganar o perder): el guion de botones no lo consigue.

## Segunda prueba en consola (22-12, Vita .74)
- ✅ VPK instalado manejando VitaShell a distancia (abrir, ✕ sobre el VPK, aceptar): `eboot.bin` de la consola con el mismo tamaño que el compilado. `app install` del agente no se volvió a usar.
- ⬜ `data.win`: por FTP se cortó a los 797 MB (VitaShell quedó cerrado). Con `fs upload` llegaron los 1031 MB a tramos, pero la verificación final sale «Denied by file policy» con la carpeta aprobada; el archivo no quedó en la consola. El juego no se ha arrancado.
- Para retomar: repetir el mismo `fs upload` (guarda el avance) o copiarlo por FTP o USB; `--skip-hash` está documentado para archivos grandes y no se ha probado.

## Primera ejecución en una Vita (22-12, .79, instalada y copiada a distancia)
- ✅ Arranca y llega al título. Primer arranque: prepara las texturas una vez (unos 60 s). Partida nueva: ranura, fecha de nacimiento e introducción.
- ✅ Menú MODS, contador de rendimiento, botones de PlayStation y las 4 letras del sistema (la estrecha sale igual que la normal). El cuadro azul del emulador no sale.
- ✅ Menús: 60 pasos y 50-61 dibujos por segundo. Relojes medidos: 444/222 MHz.
- ⬜ **MUY LENTO con terreno en escena**: en la introducción 16 pasos y 8 dibujos por segundo, `[CPU-bound]`, unos 110 ms de lógica por fotograma (sobre todo `terrain_Step_0/1/2`); en la pantalla de carga, 7 pasos. Es lo siguiente a resolver. Combate sin medir.
- ✅ Primera optimización, medida en una Vita (22-12): introducción de 16-17 a 17-18 pasos y 9 dibujos por segundo; lógica de ~111 a ~101 ms (un 9 % menos; en la carga, ~12 %). Búsqueda de variables y división en C (`tools/comun/variables.c`, 649 millones de respuestas iguales en el PC) y lo más caro con `-O2` (`tools/calientes.txt`).
- ✅ El primer combate arranca y se ve bien en la consola. ⬜ **Muy lento**: 7-10 pasos y 4-5 dibujos por segundo, `[CPU-bound]`, 185-240 ms de lógica (`terrain_Step_0` 75 ms y `terrain_Step_1` 57 ms por fotograma). Hace falta otro enfoque: reescribir en C los bucles del terreno o no ejecutarlos para las losetas quietas.
- Para cerrar los avisos del combate hay que mantener ✕ unos 9 s (con 0,5 s el juego, tan lento, no lo recoge).
- 🖥️ Análisis (22-12): `terrain` es **un solo objeto** que recorre todas las losetas cada paso. En el PC, terrain Step 0/1/2 + unidades + control cuestan ~6 ms por paso en combate (2,1 / 1,5 / 0,3 / 1,3 / 0,8); en la Vita, ~190 ms. El código ARM generado es razonable (`ldr`/`str` sueltos, registros en variables) y la memoria es con caché: la diferencia es la consola. Para 50-60 fps en combate haría falta ~12 veces menos, es decir, reescribir en C la lógica del terreno y las unidades (saltando lo que no cambia).
- 🖥️ Recuento de líneas (primer combate, 88 losetas): cada paso ejecuta unas 7.700 líneas en `terrain_Step_0`, 8.800 en `Step_1` (líneas 257-258: 88×11) y 2.200 en `Step_2`: no hay un bucle único que reescribir, es un trabajo repartido por loseta. Aunque el terreno entero costara cero quedarían ~55 ms en la Vita (unidades 18, control 15, dibujo 23 o más): como mucho ~3 veces más rápido, no las 12 que hacen falta.
- 🖥️ Reescritura, primer trozo (sin medir en la Vita): leer de una lista y comparar dos números, en C (`tools/comun/variables.c`); 2.183 millones de respuestas iguales a las del motor en el PC y el combate se ve bien en el emulador. Siguiente: escribir en una lista (`f_2997110`), convertir a número (`f_2998c70`) y liberar (`f_401070`/`f_401570`).
- ⬜ Sin probar: opción BOTONES = XBOX, atajo SELECT + L + R (las pulsaciones de L y R del agente no llegan al juego), panel trasero, sonido escuchado.
- Camino sin manos: VitaShell por el agente (instalar), su FTP (datos, `opciones.txt`, `eboot.bin`). `fs upload` de `data.win` se rechaza al verificar.

## Combate en la Vita .74 (23-12, 444/222 MHz, primer combate, turno del jugador en reposo)
| Version | ms por paso | Pasos por segundo | Que cambia |
|---|---|---|---|
| v16 | 55 | 18 | sin calma activa |
| v18 | 47,5 | 21 | modo calma; el freno pasa a ser la GPU |
| v25 | 43 | 23-24 | sombreado de casillas, agua y objetos en version corta |
| v26 | 35,6 | 28 | el control general tambien se calma |
| v29 | 36,7 | 27-29 | textos en C (`texto.c`) y casillas pintadas de delante a atras |
| v30 | 28,8 | 34 | `memcpy`/`memset` del juego nativos y menos avisos entre hilos (ojo: medido en otra pantalla, «Confirm Action») |
| v31 | 31,9 | 32 | `terrain Step_1` tambien se calma: logica 7,7 ms, dibujo 19,4, motor 2,9 |
| v33 | 28,0 | 38 | paneles un fotograma si y otro no (medido en «Confirm Action»; en esa misma pantalla la v30 daba 28,8) |
| v34 | 22,1 | 47 | el mundo (`combat_draw_control Draw_0`) tambien un fotograma si y otro no, alternando con los paneles (misma pantalla que la v33) |
| v35 | 19,7 | 51 | cuando el mundo se repite, su superficie ni se borra ni se pinta en la GPU (`sobra` en gfxq.c); medidores de depuracion apagados |
| v36 | 17,4 | 57-58 | mundo y paneles se rehacen uno de cada tres fotogramas (`at_dibujo` = 3), en fotogramas distintos (misma pantalla) |
| v38 | 17,0 | 59 | el recorte de pantalla solo se pide a vitaGL cuando cambia |
| v39 | 16,9 | 60 | cada pieza de la casilla con su profundidad (arreglo de imagen) |

- ✅ **Modo calma** (`tools/comun/calma.c`): aprende que cambia cada evento de terreno, unidades y control; si se repite, aplica solo eso y corre entero cada 4-8 pasos. Se aparta con botones, palancas, tactil y durante la carga. En la v26: logica 15,6 ms, dibujo 13,4, motor 4,6 `[CPU-bound]`. Se apaga con `at_calma` (en el PC, `H2_CALMA=0`).
- 🖥️ En el PC, con y sin calma, los turnos siguen el mismo orden hasta la ronda 3; las animaciones van a otro momento y algun paso llega unos instantes mas tarde. ⬜ Ataques, muertes y final de combate con calma. ⬜ Velocidad mientras se mueve el cursor o hay ataques (la calma se aparta: sera menor).
- ✅ **GPU**: `shader_tile_body` gastaba 30 de los 48 ms. Version corta (`tools/comun/sombras.h`): 25,6 ms. 🖥️ `tools/h2/sombras.py`: 18 millones de pixeles, diferencia maxima 1 de 255. `GPU_BANCO` en `gfx.c` mide que dibujo cuesta.
- La .74 tiene la palanca derecha gastada (91 en vez de 128 en reposo): margen mayor en esa palanca.
- `vita-elf-create` aborta con ciertos tamanos: `build.sh` enlaza otra vez con un hueco.
- ✅ Textos nativos (`tools/comun/texto.c`), pintado del terreno de delante a atras (`grupo()` en `gfxq.c`) y copias de memoria nativas: imagen correcta en capturas de la consola (v29-v31). 🖥️ En el PC: 1,1 millones de letras y 28,5 millones de copias comparadas con las originales, ninguna distinta.
- ✅ Terreno en calma (v31). 🖥️ En el PC se salta el 73 % de los `Step_1` (antes 12 %) y los turnos y posiciones de la partida de prueba salen iguales; solo cambia la fase de las animaciones. Corregido de paso: una casilla con una unidad quieta podia quedar un instante como vacia.
- ⬜ **Lo siguiente**: `draw_all_terrain`, 9 ms por fotograma (`shader_set` y envio por casilla). Las cifras por guion de la v28 y v29 (2,2 ms) no valen: se pintaban las mismas casillas (52 + 71), asi que lo mas probable es que el muestreo se saltara ese rato mientras el hilo de dibujo despertaba en cada orden. Tampoco vale, por lo mismo, el reparto logica/dibujo de esas versiones; el total por fotograma si.
- ✅ Paneles (`general_control_Draw_64`) un fotograma si y otro no, repitiendo las ordenes graficas grabadas (`atajos.c`, `vr_repite` en `gfxq.c`): se ven bien en 4 capturas de la consola (v33). Bit 0x40 de `at_calma`. ⬜ Con el cursor en movimiento, ataques y otros menus.
- 🖥️ Herramientas: `H2_RELOJ=1` (reloj simulado en el PC: menus unas 4 veces mas rapidos y partidas repetibles) y `PC_MUESTRAS` + `tools/vita_run/pc.py` (reparto del tiempo por funcion en la consola; quitar al acabar).
- ✅ Mundo repetido (v34, bit 0x80 de `at_calma`): solo si la vista y la proyeccion no han cambiado; imagen correcta en 4 capturas de la consola. Las animaciones del mapa se ven a la mitad de fotogramas que la logica. ⬜ Con enemigos moviendose, ataques y cursor.
- v36 en la consola: las animaciones del mapa y de los paneles se refrescan unas 20 veces por segundo en reposo.
- ⬜ Moviendo el cursor: v36 23,5-27,5 ms; v39 23,1-27,5 ms (35-41 pasos por segundo) y un tramo de 39 ms. Al tocar botones el modo calma se aparta y todo corre entero. Es lo siguiente: logica 10-12, dibujo 9-10.
- ⬜ Sin medir: enemigos moviendose, ataques, muertes, final de combate.
- ✅ **v40, medida en la .79** (23-12, 444/222 MHz, FPS en «60»). Pensada para el cursor, **pero no lo mejora**:
  - Con botones, paneles y mundo se rehacen por turnos en vez de los dos en cada fotograma; tras la pulsación la calma se recupera en una pasada si no hay nada nuevo; al soltar la cruceta solo hay dos pasos enteros. Bit 0x100 de `at_calma` (en `prueba.txt`: `511 1 1 3` con ello, `255 1 1 3` sin ello).
  - Orden de enlace: guiones calientes, capa nativa y motor juntos (el programa tiene 78 MB de código y muchas de esas llamadas daban un salto intermedio).
  - La capa de Direct3D ya no compara nombres de interfaz en cada llamada.
  - Cursor quieto en el mapa: 19,1-19,3 ms, 51-54 pasos por segundo `[CPU-bound]` (v39: 19,6 ms, en otra partida). Logica 7,6, dibujo 6,5.
  - Cursor moviendose una casilla cada 0,33 s, misma version: con el bit 0x100, 38,0-38,6 ms; sin el, 35,4-39,4 ms. Los dos tuvieron un primer tramo de 53 ms. Logica ~20, dibujo ~11.
  - Es decir, el bit 0x100 no ayuda (si acaso, estorba): sin el corren unos 740 eventos enteros grabados o ligeros por tramo y con el unos 1.200, y grabar cuesta mas que correr sin mirar. Queda puesto en la v40; se apaga con `255 1 1 3` en `prueba.txt`.
  - Memoria al arrancar: a vitaGL le quedan libres 6,4 MiB de los 112 de VRAM. RAM: newlib 47 MiB y heap del juego 13,5 MiB; ⬜ total sin sumar.
- ✅ **v41, medida en la .79** (23-12, 444/222 MHz, FPS en «60», mismo punto que la v40). **Tampoco mejora el cursor**:
  - Prueba: con la cruceta sola, los eventos que no la miran siguen en calma (bit 0x400 unidades, 0x800 `terrain Step_1` y `Step_2`), salvo unidades con la camara en marcha. Cuatro tramos de ~38 s alternos, moviendo el cursor cada 0,33 s:

    | Calma | 1.ª vez | 2.ª vez |
    |---|---|---|
    | 3583 (con todo) | 40,6 ms, 24,6 fps | 43,0 ms, 23,3 fps |
    | 255 (sin nada de la v40 ni la v41) | 37,9 ms, 26,4 fps | 44,8 ms, 22,3 fps |

  - Empate: la misma version varia mas (4 fps) que la diferencia entre las dos. Por eso **0x100, 0x400 y 0x800 quedan apagados de fabrica** (`at_calma = 0xff`); se encienden con `3583 1 1 3` en `prueba.txt`.
  - Ademas tenia un defecto pequeño, en el PC: en el fotograma en que una pulsacion pone en marcha la camara, las unidades iban un paso por detras (3-5 pixeles). Con 255 no pasa. La lista de dibujo sale igual en los dos casos (93 y 80 fotogramas).
  - Cursor quieto: 18,9-19,5 ms, 51-53 pasos por segundo, como la v40.
  - Reparto moviendo el cursor `[CPU-bound]`, ms por fotograma: mundo 9 (de ellos `draw_all_terrain` 7), `terrain Step_0` 6, paneles 5-6, `unit Step_0` 4,5, `terrain Step_1` 4,5, `general_control Step_0` 3. Ninguno manda: hay que abaratar todos.
  - La v41 final (la de fabrica, 0xff) se instalo y arranca hasta el titulo; las cifras de arriba son de la compilacion de prueba, cambiando la calma con `prueba.txt`.
- ⬜ **Lo siguiente**: la calma no da mas de si con botones; bajar lo que cuesta un paso entero (~20 ms de logica y ~14 de dibujo). Antes, una medida menos ruidosa: mismos fotogramas y mas tramos. Con el cursor quieto faltan ~2,5 ms para 60.
- 🖥️ **v42, medida de `draw_all_terrain` en el PC** (contador temporal, ya quitado), por fotograma: 1595 us para 86 casillas; `shader_set` 173 veces (165 us), `shader_reset` 173 (624 us, casi todo enviar la casilla), `shader_set_uniform` 1560 (316 us). En la Vita el guion entero son 6,6 ms.
  - El efecto de casilla **no se puede quitar**: sin el se ven las paredes de las columnas enteras (orillas, sombras y fosos salen de el).
  - ⬜ Lo que queda para ganar: pintar la casilla en nativo (efecto, ajustes y envio) sin pasar por el motor. Estimado ~4 ms de los ~40 con el cursor en movimiento.
- ✅ **v42, probada en la .79 y descartada**: mundo y paneles por turnos con el cursor en marcha (mundo tambien con la camara moviendose), con una opcion FLUIDEZ en MODS.
  - En «60», moviendo el cursor cada 0,33 s: con ello 26,5 y 27,6 fps; sin ello 26,7 y 25,4. Sin diferencia.
  - Motivo, con un contador nuevo en el registro («dibujo repetido»): el modo calma ya reutiliza el dibujo ~1 vez por fotograma (1,05), y por turnos queda en 1,0.
  - No se deja en el codigo (copia local en `work/v42_fluidez_descartado.patch`).
  - Tambien descartado, en el PC: saltar pasos de las unidades. Las cinco desaparecen de la lista de dibujo (93 de 93 fotogramas).
- ⬜ **Meta actual: 30 fps estables moviendo el cursor**, con la logica a 60 pasos (criterio de Valdis). No llega: la logica sola son ~23 ms por fotograma, y harian falta ~12. Queda reescribir en nativo la logica del terreno, las unidades y los paneles.
- ✅ **v44, medida en la .74** (23-12, 444/222 MHz, FPS en «60»): **un dedo apoyado en el panel trasero dejaba el juego a 20 pasos por segundo**.
  - El panel hace de LT y RB. Un contacto que no se levantaba contaba como RB pulsado siempre (`mando 00000200` en el registro) y el modo calma no entraba nunca. Al jugar, los dedos descansan justo ahi.
  - Ahora un contacto deja de contar a los 1,5 s, hasta que se levante (`rear()` en `imports_ext.c`). A cambio, LT y RB no se pueden mantener desde el panel mas de ese tiempo.
  - Cursor quieto, con el panel en «SOLO ARRIBA»: v43 51,3 ms (20 pasos por segundo); v44 21,6-21,9 ms (47-48), con el muestreo del perfil encendido, que tambien cuesta.
  - Las medidas de la v39 a la v42 no estaban afectadas (`mando 00000000`).
  - Moviendo el cursor sigue igual: v43 con el panel apagado, 36-48 ms; v44 con perfil, 34-52 ms.
  - ⬜ Falta probarla con las manos: dedos detras mientras se juega, y toques cortos de LT y RB.
- ⬜ **FPS automatico (v43)**: solo se salta dibujos si eso acelera el juego. Compila y arranca, pero ese modo no se ha medido.
- **Perfil moviendo el cursor (v44, 233 fotogramas, 34,9 ms)** `[CPU-bound]`: leer variables (`yyvar`) 5,1 ms, compararlas (`vc_compara`) 2,4, leer listas (`vc_lee`) 1,0; el resto, muy repartido (ninguna otra funcion pasa de 0,6 ms). Por capas: propio 13,5, motor 12,4, guiones 7,8, sistema 1,2.
  - ⬜ Siguiente prueba: juntar en memoria las variables de cada casilla. La tabla de `yyvar` ocupa 512 KiB y las reparte al azar; se supone que el coste son fallos de cache, sin comprobar.
- ✅ **v45, medida en la .74** (23-12, 444/222 MHz, FPS en «60», cursor quieto en el mapa): **18,1 ms, 56 pasos por segundo** en los dos tramos con el arreglo. Sin el, 20,9 ms (48) en un tramo y 18,2 (54-55) en el otro.
  - Causa: el dibujo del mundo se rehacia de mas. Una marca que pone `terrain Step_1` (variable 10d2, 86) y quita el dibujo (2) ya estaba en 2 cuando el terreno se salta su paso; la calma lo tomaba por un valor raro. Segun en que paso cayera, el mundo se rehacia 1 de cada 2 veces o 1 de cada 3. Con el arreglo (bit 0x8000) siempre 1 de cada 3.
  - Bit 0x4000: con la cruceta cuenta que el cursor cambie de casilla (variable 8ce), no que siga apretada, y tras pulsar no se olvida lo aprendido. En la v45, moviendo el cursor, 33-40 ms (y un tramo de 53) con ello y 36-43 (y uno de 26) sin ello: ruido parecido a la diferencia, no se puede dar por ganado.
- ✅ **v46: ademas, soltar la cruceta no recalcula nada y al apretarla corren enteros 2 pasos en vez de 4 (bits 16-17 de `at_calma`). Encendido de fabrica (`0x1c0ff`). Medida en la .74 en el mapa (23-12, 444/222): quieto 18,1-18,5 ms con ello y 18,3-19,6 sin ello.
- ✅ **v47, medida en la .74**: las lecturas de variables (`yyvar`, 5,1 ms por fotograma en el perfil de la v44) comprueban numero y generacion de una vez, van en ensamblador y cada variable tiene un sitio de reserva (`varcache.h`, `variables.c`). En el mapa, quieto: 17,4-18,1 ms. Moviendo el cursor, con la misma cantidad de toques, igual que la v46: no se puede dar por ganado.
  - Aviso: la primera tanda (`ab_v47`, 16,8-17,0 ms) acabo en «Choose Direction» y no en el mapa; no vale para comparar. Mirar siempre la captura.
- ✅ **Paneles y mundo, 1 de cada 4 fotogramas en reposo** (`at_dibujo` = 4; antes 3), alternado 3/4/3/4 en la .74 en el mapa con la v47: 17,4-17,6 ms (57-58 por segundo) con 3 y **16,9-17,0 (59-61)** con 4. A cambio, las animaciones del mapa en reposo se refrescan 15 veces por segundo y no 20; al pulsar algo se redibuja como antes. De fabrica desde la v48, comprobada en la .74 sin `prueba.txt`: 16,9-17,1 ms (58-59) quieto y 28-34 ms moviendo el cursor.
- Descartado: esperar solo 4 pasos tras un fallo de la calma (bit 0x40000, apagado). En el PC, tocando la cruceta cada 8 pasos, los eventos corren enteros igual que sin el.
- ⬜ **Moviendo el cursor** `[CPU-bound]`: tocando rapido la camara se mueve y casi todo corre entero (control, paneles y mundo, el 100 %); en los peores tramos, 45 ms. Repetir menos no basta: hay que abaratar el paso entero (casilla y dibujo del terreno en nativo).
  - PC, moviendo el cursor: casillas, cursor y cartel iguales. En 1 de unas 10 pulsaciones miradas la ficha de arriba cambio unos fotogramas tarde.
  - PC, partida con movimientos y ataques fotogramas 3920-6200: mismas acciones y mismo resultado que sin atajos en los 8 comparados a ojo.
- Descartado en el PC: `terrain Step_0` un paso si y otro no (parpadea el cartel del cursor); quitar los cambios de efecto repetidos al dibujar casillas (~10 % de `draw_all_terrain`).
- ✅ **v51, medida en la .67** (23-12, 444/222 MHz, FPS en «60», mapa de combate). Dos cosas, encendidas de fabrica (`at_calma = 0x9c0ff`):
  - **Mapa desplazado con la camara en marcha** (bit 0x80000): el mundo grabado se repite movido lo mismo que la camara y se redibuja 1 de cada 3 fotogramas. Con la v49: 30-34 ms con ello y 34-44 sin ello, dos parejas. En la v51 el dibujo pasa de ~11-12 a ~7 ms mientras la camara se mueve. Si la camara no se mueve no actua (la primera prueba de la v49 cayo ahi: mirar «mundo desplazado» en el registro).
  - **Ajustes de efecto en nativo** (`f_29c3200` y `f_2abd880`, `llamadas.c`; bit 0x100000: por la original): redibujando mapa y paneles en todos los fotogramas, 27,9 ms con ello y 28,9-29,2 sin ello, dos parejas. En el PC, 2,3 millones de ajustes y 3,8 millones de copias comparados en cada una de dos partidas, 0 distintos.
  - Moviendo el cursor, en conjunto: 27-35 ms (28-37 por segundo); sin mapa desplazado, 28-37 (tramos con el cursor en marcha).
- ⬜ **Siguiente en nativo**: la logica, que moviendo el cursor es ya lo que manda (15-20 ms de ~29): `terrain Step_0`, `terrain Step_1`, `unit Step_0` y `general_control Step_0`, ~2-2,5 ms cada uno. `work/nativo/resumen_gml.py <dir>` saca un resumen por lineas de cada guion.
- ✅ **v52** (la v51 con todo encendido de fabrica), vista en la .67 sin `prueba.txt`: mapa, unidades y cursor en su sitio. Moviendo el cursor, tramos de 30-39 ms y el primero, recien llegado al mapa, de 49: **los 30 fps estables aun no estan**. RAM y VRAM sin mirar en esta version.
- ✅ **v53, medida en la .67** (24-12, mapa de combate). El traductor (`junta` en `tools/aligera.py`) reconoce «lista[i] comparada con un numero», el patron que mas se repite en los guiones, y lo hace con funciones nativas (`yyvar2`, `vc_lee2`, `vc_escribe2`, `vc_compara2` en `tools/comun/varcache.h`): 32.247 variables, 10.197 comparaciones y 2.944 elementos de lista. El VPK pesa 0,3 MB menos. `JUNTA=0` al compilar lo apaga.
  - 🖥️ En el PC: 253 M de comparaciones, 0 distintas, 0 excepciones. Los volcados cambian entre versiones lo mismo que entre dos partidas iguales (azar). Los caminos cortos que solo existen en la Vita no los prueba el PC: revisados a mano.
  - Todo rehecho siempre, camara quieta (`prueba.txt` = `639039 1 1 4`), v52/v53/v52/v53: **28,2 / 26,6 / 28,0 / 26,6 ms**; logica ~6,9 a ~6,4 y dibujo ~16,7 a ~15,9.
  - Uso normal: quieto 60 fps en las dos. Con la camara en marcha, tramos de mas de 20 ms: v53 27,5-30,9 y v52 25,0-30,1 de media por pasada; el recorrido del cursor no fue igual y **ahi la mejora no se distingue**. Los picos siguen en 33-37 ms `[CPU-bound]`: **30 fps estables aun no**.
  - Memoria: RAM de usuario libre 153 MiB al arrancar y 129 MiB en el minimo del registro; ⬜ total usado sin sumar. VRAM: 2,2 MiB libres en el minimo, unos 110 de 112 `[VMEM-bound]`: muy justa.
- ✅ **v54-v57, medidas en la .67** (24-12, 444/222 MHz, mapa de combate, cursor en marcha): **de 30-32 ms a 21-22 ms por paso (de ~32 a ~46 FPS)**. Quieto sigue a 60. **60 moviendo el cursor aun no** `[CPU-bound]`.
  - **Prueba repetible**: `ux0:data/faetactics/recorrido.txt` = `numero pasos paso:botones:duracion,...`. Con un numero nuevo el juego se pulsa solo contando pasos y deja en `run.txt` media, mediana, 95 %, peor y el detalle por paso tras cada toque. La primera vuelta tras arrancar sale 3-5 ms peor: no comparar con ella. Mirar siempre la captura (una tanda entera se midio por error en el cartel «Battle!»).
  - **Causa**: con la camara en marcha, copias de su posicion (y del raton o del sitio en pantalla) avanzan 1 o 2 por paso; `calma.c` las tomaba por contadores, apagaba el atajo y castigaba el evento 40 pasos. Ahora se reconocen (`es_copia`; 0x200000 = como antes) y el castigo es de 4 (0x40000). Normal 31,0 a 25,6 ms (3 parejas); rapido 33,6 a 28,7 (2).
  - Recuperados 0x100 (paneles y mundo por turnos al pulsar, ~1,4 ms, 2 parejas) y 0x400/0x800 (~0,3, dentro del ruido): en la v40-v41 se apagaron con una prueba demasiado ruidosa.
  - **Presupuesto por paso** (0x400000; tras la cruceta, 0x800000): lo que no urge pasa a uno de los 3 pasos siguientes. El 95 % de los pasos baja de ~48 a 35-41 ms.
  - v57, todo de fabrica (`at_calma = 0xcdcdff`), sin `prueba.txt`: normal 25,5 (primera vuelta) y 21,6 ms; rapido 22,1.
  - Coste en fidelidad: en los ~5 pasos tras un toque, el cartel «Move» y el resalte de la casilla pueden llegar tarde.
  - 🖥️ En el PC, partida con movimientos y ataques hasta el fotograma 6300: mismas acciones y pantallas que sin atajos en los 8 momentos mirados. La primera version perdia un «confirmar» (aplazaba tambien con los botones de accion): corregido en la v57.
  - Memoria: igual que la v53 (VRAM 2,2 MiB libres, RAM de usuario 129 MiB libres en el minimo). Audio 0,13 ms por bloque.
  - ⬜ Para 60: un paso sin ningun evento entero ya cuesta ~12-13 ms y los enteros suman ~8 de media. Siguiente: control `Step_0` (corre entero los 8 pasos tras el toque) y lo que cuesta el paso vacio (motor ~4 ms).
- ✅ **v58, medida en la .74** (24-12, 444/222 MHz, mismo recorrido fijo, alternando con los valores de la v57): el mapa desplazado se redibuja 1 de cada 5 fotogramas, hasta 7 si el paso va cargado, y 1-2 pasos despues de cambiar de casilla (0x4000000, de fabrica: `at_calma` = 0x7cdcdff).
  - Ritmo normal: 21,65 y 21,19 ms con v57; **20,89 y 20,68** con v58. Rapido: 22,68 y 22,84; **21,52 y 21,27**.
  - El 95 % de los pasos baja de 34,5-39,8 ms a 33,3. **60 moviendo el cursor aun no** `[CPU-bound]`.
  - A cambio, mientras la camara se mueve las animaciones del mapa se refrescan menos veces.
- ✅ **v59-v60, probado en la .74 y descartado** (24-12): repartir las unidades entre los pasos tras un toque. Sin ello 20,56 y 20,35 ms; con ello 20,55 y 20,39. Copia en `work/v59_reparte_unidades.patch`.
  - El reparto por paso ya es plano (18-27 ms, tambien con pocos eventos enteros): repartir mas no da. Falta bajar lo que cuesta un paso base (motor, mundo desplazado y eventos por turno).
  - ✅ Arreglado un cuelgue del medidor de pruebas (leia el nombre de un guion con un puntero caducado; volcado de la v59).
  - ⬜ Sin medir: a 500 MHz (lo sube el usuario; calienta y gasta mas bateria).
- v61-v64 (24-12), bloqueo a 30 pedido por el usuario ("por debajo de 50 bloquealo en 30 como en valdis"), en "AUTOMATICO 60-30" (de fabrica):
  ✅ (.74, v64) si dos tramos de 30 pasos pasan de 20 ms queda en 30 dibujos y 60 pasos; vuelve a 60 tras 1,5 s sin cruceta ni palancas (minimo 3 s en 30).
  ✅ Mapa de combate: 60/60 en reposo; moviendo el cursor, 60 pasos y 30 dibujos. RAM libre ~129 MiB, CDRAM libre minima 2277 KiB `[VMEM-bound]`, audio 115 us.
  ✅ (.74, v65) la espera se duplica si recae antes de 6 s (3, 6 y 12 s en un recorrido con pausas de 4 s) y en reposo vuelve a 60/60.
  🔴 Turno enemigo (.74, v65, 24-12): la pantalla baja a 14-33 fps y el juego va a camara lenta, a 26-44 pasos por segundo en vez de 60
  `[CPU-bound]`. El bloqueo a 30 no basta: la logica cuesta 28-39 ms por fotograma dibujado. Con la calma apagada es peor (38-57 ms).
  Muestras (v66p, ventana peor, 38 ms): propio 17,9 (calma 3,5, yyvar2 3,2, vc_compara2 2,2), motor 11,6, guiones 6,9.
  El arnes de PC reproduce este turno con `PADF=pad_ene.txt` (`work/hasta5.sh`). Lo que mas impide el atajo de calma ahi es el limite
  "no pasar de lo visto" en contadores de paso fijo.
  - Descartado (v67): dar 8 pasos de margen a los contadores con decimales. En todos los eventos atasca el turno (visto en el PC); solo en el
    terreno va bien pero en la Vita no gana nada (logica 24-47 ms). Copia en `work/v67_margen_terreno.patch`.
  - Descartado (25-12): rehacer unidades y terreno la mitad de veces. En el turno enemigo del PC (fotogramas 6400-7300) se rehacen enteros el
    60-100 % con o sin el cambio; solo ahorra en las esperas. Copia en `work/unidades_lentas.patch`.
  🖥️ (24/25-12) Combate entero en el PC con la calma puesta (`work/bot_gen.py 4`): ataques, heridos, retiradas, subidas de nivel, caidas,
  pantalla DEFEAT y batalla nueva, sin excepciones. El guion lleva azar: no sale igual cada vez.
  ✅ **Fuga de memoria arreglada (v68, .79, 28-12)**: el juego se caia tras ~40 min (`[RAM-bound]`, newlib 128 MiB lleno). En cada fotograma pide la
  pantalla, el dispositivo y el adaptador de graficos (DXGI) y `com.c` creaba un objeto nuevo cada vez (356 B; dos no los suelta nunca). Ahora es
  uno solo de cada, como en Windows. Quieto en el mapa: fija en 63 MiB del minuto 3,5 al 10 (antes +1,4 MiB por minuto). ⬜ Sesion larga de juego.
  Para buscar fugas: `MEMDBG=1 bash tools/vita_run/build.sh` (`memdbg.c`: quien pide memoria, cada 30 s en `run.txt`); y `com.c` avisa si
  algun tipo de objeto se acumula.
  Combate jugado mirando la pantalla (`work/j.sh`): 5-6 rondas, enemigos, Chico herido y su dialogo; ahi se quedo congelado.
  ⬜ En la Vita: el mismo guion como `recorrido` se atasco las tres veces en la ronda 1 con el cursor suelto (causa sin averiguar; el juego no
  se cayo en ~40 min). Falta jugar un combate a mano en la consola hasta el final.
  ⬜ El cartel "Hold X to Continue" a veces necesita una tercera pulsacion (visto en v61 y v63; causa sin averiguar).
  Cuidado: las medidas "automaticas" de v62-v64 antes de las 17:20 fueron a 30 fijos: el agente da por hecha una subida con el mismo archivo
  de origen y destino. Para repetirla hay que usar otro nombre de origen. La .74 queda con la opcion en automatico (antes "60").
