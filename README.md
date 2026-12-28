# FAETACTICSVITA

**Español** · [English](#english)

Port no oficial de **Fae Tactics** (Steam) para PS Vita, hecho con ayuda de una IA (Claude).

> **Estado: experimental (prealpha).** En una PS Vita arranca, carga una partida y entra en combate. En reposo va a 60 FPS; al mover el cursor se fija en 30; en el turno enemigo baja a 14–33 y el juego va a cámara lenta. **Aún no se ha terminado un combate en la consola** ni se ha probado guardar o el sonido. Lista completa en la [hoja de ruta](docs/ROADMAP.md).
> Aquí **no hay nada del juego**: ni datos, ni código traducido, ni VPK. Hace falta tu copia de Steam (App ID 995980, build 6640916).

## Cómo funciona
El juego es de GameMaker compilado a código nativo de Windows (YYC). Las herramientas de este repositorio traducen ese código x86 a C en tu PC, lo compilan para la Vita y lo unen a una capa que sustituye a Windows, Direct3D 11 y el sonido. El resultado es un VPK **personal**: contiene código derivado del juego y no se puede compartir.

Los archivos del juego se copian **tal cual** desde Steam. La Vita lee el `data.win` original de 983 MiB sin cargarlo entero, y en el primer arranque prepara una caché de texturas (~115 MiB) en la tarjeta.

## Instalar
1. Compila tu VPK (abajo) e instálalo con VitaShell. En la consola hace falta `libshacccg.suprx`.
2. Copia los 5 archivos de la carpeta de Steam a `ux0:data/faetactics/`:
   `data.win`, `fae_tactics.exe`, `music_doro_boss.ogg`, `options.ini`, `steam_api.dll`.
3. Deja al menos 200 MiB libres. El primer arranque tarda más: prepara las texturas y los shaders.

Las partidas se guardan en `ux0:data/faetactics/home/`. Puedes añadir tus propias letras `.ttf` en `ux0:data/faetactics/fuentes/`.

## Controles
![Controles](docs/controls.png)

| Vita | Juego |
|---|---|
| Stick izquierdo / cruceta | Mover |
| ✕ ○ □ △ | A, B, X, Y del mando |
| L / R | LB / RT |
| START / SELECT | Start / Back |
| Tocar la pantalla | Ratón: un dedo, botón izquierdo; dos dedos, botón derecho |
| SELECT (toque corto) | Menú MODS: FPS, letra y panel trasero. El juego queda en pausa |
| SELECT mantenido | El SELECT del juego (guía rápida) |
| SELECT + L + R | Menú TRUCOS (mostrar rendimiento) |

Los botones se ven en pantalla con los símbolos de PlayStation. En MODS, la letra puede ser la original, una de cuatro del sistema de la Vita o una de las 15 incluidas.
| Panel trasero | Arriba: izquierda LT, derecha RB |

## Sacar tu VPK personal (un solo paso)
```powershell
python tools/vpk_personal.py "C:/Program Files (x86)/Steam/steamapps/common/Fae Tactics"
```
Comprueba que tu juego sea la versión admitida (SHA-256), traduce su código, compila y deja el VPK en `build/personal/`. La primera vez tarda **más de una hora**. Opciones: `--imagenes <carpeta>` (tu `icono.png`, `fondo.png`, `logo.png` y `arranque.png` para la LiveArea; pide Pillow), `--procesos N` y `--comprobar` (solo mira que esté todo).

**Qué lleva:** el código del juego traducido desde tu copia (por eso no se comparte), la capa de la Vita con los atajos de rendimiento de este repositorio y las letras libres del menú MODS. No lleva datos del juego: los copias tú, tal cual.

**Antes hace falta:** Windows con Python 3 y MSYS2 (`pacman -S mingw-w64-i686-gcc`), y WSL (Ubuntu) con `python3`, `binutils`, `make`, `bc`, [VitaSDK](https://vitasdk.org) (con math-neon, vitaShaRK, SceShaccCgExt y taihen) y las fuentes de [vitaGL](https://github.com/Rinnegatamante/vitaGL) en `~/vitadeps/vitaGL` (o `--vitagl <ruta>`; probado con el commit `e1473ff`).

**No hay VPK público para descargar:** el VPK necesita el código traducido del juego. La herramienta va en el zip de cada [release](https://github.com/Botarguirix/FAETacticsVita/releases).

## Compilar paso a paso
Windows con MSYS2 y WSL (Ubuntu) con [VitaSDK](https://vitasdk.org) y las fuentes de [vitaGL](https://github.com/Rinnegatamante/vitaGL). En WSL, copia `fae_tactics.exe` a `~/fae/fae.exe` y:

```bash
bash tools/dis_all.sh          # desensamblar el .exe
bash tools/prep.sh             # delimitar funciones
bash tools/build_all.sh 4      # traducir a C y compilar para ARM (largo)
bash tools/vita_run/vitagl.sh  # vitaGL privada
bash tools/vita_run/build.sh   # enlazar y hacer el VPK
```
`tools/vita_run/gen_com.py` (en Windows) genera antes las tablas de Direct3D. Detalles en `docs/`.

## Documentos
[Viabilidad](docs/VIABILIDAD.md) · [Hoja de ruta](docs/ROADMAP.md) · [Pruebas](docs/TESTING.md)

## Licencias de terceros
Letras de `fuentes/`: SIL Open Font License 1.1, avisos y texto en [LICENCIAS.txt](fuentes/LICENCIAS.txt). `stb_vorbis` (Sean Barrett): dominio público o MIT, texto en el propio archivo.

## Aviso legal
Proyecto de aficionados sin relación con Endlessfluff Games ni Humble Games. Fae Tactics es de sus dueños. Compra el juego.

---

## English
Unofficial **Fae Tactics** (Steam) port for PS Vita, made with the help of an AI (Claude).

> **Status: experimental (pre-alpha).** On a PS Vita it boots, loads a save and enters battle. 60 FPS while idle; locked to 30 while moving the cursor; the enemy turn drops to 14–33 FPS and the game runs in slow motion. **No battle has been finished on the console yet**, and saving and audio are untested. Full list in the [roadmap](docs/ROADMAP.md) (Spanish).
> **Nothing from the game is included**: no data, no translated code, no VPK. You need your own Steam copy (App ID 995980, build 6640916).

**How it works.** The game is a GameMaker title compiled to native Windows code (YYC). These tools translate that x86 code to C on your PC, build it for the Vita and link it with a layer that replaces Windows, Direct3D 11 and audio. The resulting VPK is **personal**: it contains code derived from the game and must not be shared. Game files are copied **unmodified** from Steam; the Vita reads the original 983 MiB `data.win` in place and builds a texture cache (~115 MiB) on first run.

**Build your personal VPK (one step).**

```powershell
python tools/vpk_personal.py "C:/Program Files (x86)/Steam/steamapps/common/Fae Tactics"
```
Checks your game version (SHA-256), translates its code, builds and leaves the VPK in `build/personal/`. The first run takes **over an hour**. Options: `--imagenes <folder>` (your `icono.png`, `fondo.png`, `logo.png`, `arranque.png` for the LiveArea; needs Pillow), `--procesos N`, `--comprobar` (check only). The VPK contains code translated from your copy (do not share it), the Vita layer with this repository's performance shortcuts and the free fonts of the MODS menu; no game data. Requirements: Windows with Python 3 and MSYS2 (`mingw-w64-i686-gcc`); WSL with `python3`, `binutils`, `make`, `bc`, [VitaSDK](https://vitasdk.org) (math-neon, vitaShaRK, SceShaccCgExt, taihen) and the [vitaGL](https://github.com/Rinnegatamante/vitaGL) sources in `~/vitadeps/vitaGL` (tested with commit `e1473ff`). **There is no public VPK.**

**Install.** Build your VPK, install it with VitaShell (needs `libshacccg.suprx`), and copy `data.win`, `fae_tactics.exe`, `music_doro_boss.ogg`, `options.ini` and `steam_api.dll` to `ux0:data/faetactics/`. Keep 200 MiB free. The first run is slower.

**Controls.** Left stick / d-pad: move · ✕ ○ □ △: A, B, X, Y · L / R: LB / RT · START / SELECT: Start / Back · Touch: mouse (one finger left button, two fingers right) · Short SELECT: MODS menu (FPS, font, rear pad; game paused) · Hold SELECT: the game's own · SELECT + L + R: cheats menu (performance counter only) · Rear pad, top: LT / RB.

**Legal.** Fan project, not affiliated with Endlessfluff Games or Humble Games. Buy the game.
