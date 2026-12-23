# Pruebas

Separar siempre: **visto en la Vita** · **solo en PC** · **sin probar**. Una cifra de PC no es una cifra de la Vita.

## En el PC, sin consola
`tools/pruebas/` usa los archivos originales del juego (se pasa la ruta de `data.win`):

| Prueba | Qué comprueba |
|---|---|
| `prueba_virtwin.c` | El archivo virtual conserva la estructura y todos los bloques salvo sonidos y texturas |
| `prueba_losetas.c` | Las losetas reconstruyen cada página píxel a píxel |
| `prueba_recorte.c` | Cada punto de un triángulo cortado lee el mismo píxel que sin cortar |
| `prueba_mezcla.c` | Volúmenes, bucles, tono y parada del mezclador |
| `prueba_datos.c` | Los 8 shaders y los 157 sonidos se encuentran |
| `prueba_letras.c` | Dibuja la página de letras del juego con otro `.ttf`, entera y por losetas, y compara |

**Arnés H2** (`tools/h2/`): el mismo C que irá a la Vita, ejecutado en Windows de 32 bits con las DLL reales. `H2_DUMP=n` guarda un fotograma de cada n, `H2_PAD="fotograma:botones[:duración]"` pulsa botones de un mando simulado, `H2_KEYS` pulsa teclas, `H2_VIRT=2` usa el `data.win` virtual con las texturas de mentira, como en la Vita; `H2_NOSTEAM=1` quita Steam. Las partidas del arnés van a su propia carpeta `home/`; **nunca** a la partida real de `%LOCALAPPDATA%`.

**Comprobar la calma** (`tools/comun/calma.c`): jugar los mismos botones con `H2_CALMA=0` y con `H2_CALMA=255` (lo de fábrica desde la v41; 3583 enciende lo que solo es de prueba), con `H2_RELOJ=1`.
- `H2_VUELCA=fotograma,…` y `H2_SALIDA=carpeta` guardan todos los números de todos los objetos en esos fotogramas; `tools/h2/lista_dibujo.py` compara la lista de lo que se dibuja. Sin `H2_SALIDA` no escribe nada (el arnés corre dentro de la carpeta de Steam).
- Sumar 512 a `H2_CALMA`: en vez de saltarse un evento lo corre y apunta (`vigila:`) lo que se habría quedado sin hacer.
- Los paneles y el mundo repetidos solo se ven enteros en los fotogramas múltiplos de 300.
- Mejor una partida cada vez, o dos: con tres a la vez no llegan al combate en 75 s.

## En la Vita
El juego escribe `ux0:data/faetactics/run.txt`: importaciones de Windows usadas, memoria, y cada 10 s un medidor con el reparto del tiempo por fotograma. Si se para, la última línea dice qué falta.

Ayudas, solo si existe el archivo en `ux0:data/faetactics/`:
- `captura.txt` con un número *n*: guarda la pantalla cada *n* fotogramas en `capturas/`.
- `mando.txt` con `fotograma:botones[:duración],…` (bits de XInput en hexadecimal, por orden): pulsa botones solo.

## En Vita3K
El VPK arranca con los cinco archivos originales en su `ux0`. Para que `captura.txt` funcione hace falta `disable-surface-sync: false`. Sus tiempos **no** valen como medida de la consola.
