# Hoja de ruta

✅ visto en una PS Vita · 🖥️ comprobado solo en PC (el juego traducido en Windows, o el VPK en el emulador Vita3K) · ⬜ sin probar o sin hacer

**Todavía no se ha usado ninguna Vita con este port: no hay ningún ✅.**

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
- ⬜ Sin probar: opción BOTONES = XBOX, atajo SELECT + L + R (las pulsaciones de L y R del agente no llegan al juego), panel trasero, sonido escuchado.
- Camino sin manos: VitaShell por el agente (instalar), su FTP (datos, `opciones.txt`, `eboot.bin`). `fs upload` de `data.win` se rechaza al verificar.
