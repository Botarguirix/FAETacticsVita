# Viabilidad de Fae Tactics en PS Vita

## El juego
| | |
|---|---|
| Copia | Steam, App ID 995980, build 6640916 |
| Motor | GameMaker Studio 2 (formato 17) compilado con **YYC**: la lógica es código x86 de 32 bits dentro del `.exe`; `data.win` no lleva bytecode |
| Imagen | 640×360, Direct3D 11 |
| Archivos | `data.win` (983 MiB), `fae_tactics.exe`, `music_doro_boss.ogg`, `options.ini`, `steam_api.dll` |

SHA-256 de la versión admitida:

| Archivo | SHA-256 |
|---|---|
| `fae_tactics.exe` | `a96b5ffd8d098cac84ae6a44bff1a1db8a09be8b08de5b697877f5722373313e` |
| `data.win` | `601f182d42e27757ede34b8c405c211632304f5a5d09fee48559b0145ae5deec` |
| `music_doro_boss.ogg` | `2a13ffe7463f94e2e89a9112ea24cbadf7707351f797568cde09636f573ad5ef` |

## Vía elegida
Sin bytecode no sirve un intérprete de GameMaker. Se hace **recompilación estática**: el código x86 del `.exe` se traduce a C en el PC, se compila para ARM y se enlaza con una capa nativa que sustituye a Windows, Direct3D 11 y OpenAL. El código traducido deriva del juego: va solo en un VPK **personal**, que cada uno compila con su copia, y nunca se publica.

Los datos no se convierten en el PC. La Vita lee los archivos de Steam tal cual; en el primer arranque prepara ella misma una caché de texturas.

## Cifras
| Medida | Valor | Dónde |
|---|---|---|
| Código traducido | 14 440 funciones, 9,5 millones de instrucciones, 0 errores del traductor | PC |
| Texturas | 81 páginas PNG, 578 MiB en RGBA, una de 8192×8192 | PC |
| Sonido | 157 sonidos; 156 PCM dentro de `data.win`, 1 OGG aparte | PC |
| Lo que el motor carga de `data.win` con la capa virtual | 2,2 MiB en lugar de 983 | PC |
| Caché de texturas en la tarjeta | ~115 MiB, sin pérdida (216 203 264 píxeles comparados, 0 distintos) | PC |

## Límites de la Vita y cómo se resuelven
| Problema | Solución |
|---|---|
| `data.win` no cabe en RAM (983 MiB) | Archivo virtual: el motor ve los sonidos y las páginas vacíos (`tools/comun/virtwin.c`) |
| Texturas de 8192×8192 y 578 MiB (la Vita admite 4096×4096 y tiene 128 MiB de VRAM) | Losetas de 256×256 en caché y un atlas de 4096×4096 con reemplazo de la menos usada (`losetas.c`, `gfx.c`) |
| Un dibujo puede cruzar varias losetas | Los triángulos se cortan por loseta (`recorte.c`) |
| Música PCM enorme | Se lee de la tarjeta mientras suena (`mezcla.c`) |
| Código x86 de 32 bits | Traductor propio x86 → C (`tools/x86c.py`) |
| 8 shaders propios | El GLSL ES que trae `data.win`, compilado en la consola |

## Riesgos abiertos
- **Rendimiento**: en Vita3K el combate va a unos 13–24 dibujos por segundo, limitado por la CPU. Es el riesgo principal; falta medirlo en una Vita.
- **RAM**: el ejecutable traducido ocupa 77 MiB; hay que medir el total en la consola.
- Todo lo que dependa del ratón (el juego admite mando).
