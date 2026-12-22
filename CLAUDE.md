# Fae Tactics → PS Vita

Hablar en **español** y con palabras sencillas. Estado y tareas: `docs/ROADMAP.md` (leerlo primero). Cifras y riesgos: `docs/VIABILIDAD.md`. Pruebas: `docs/TESTING.md`.
Reglas y conocimiento comunes: `../_VitaComun/PROMPT_INICIO.md` y `../_VitaComun/conocimiento/00_INDICE.md` (leer las guías que apliquen). Herramientas: `../_VitaComun/HERRAMIENTAS.md`.

## Separación entre proyectos
- Este proyecto vive solo en esta carpeta. De los demás proyectos solo se leen documentos; lo común se propone para `../_VitaComun`.
- Capa de la Vita en `tools/vita_run/`, C común en `tools/comun/`, traductor en `tools/*.py`, arnés de PC en `tools/h2/`, datos del juego y derivados en `work/` y `build/` (nunca en git ni en un VPK público).

## Juego
- Copia legal: Steam, App ID 995980, build 6640916. Archivo principal y SHA-256 en `docs/VIABILIDAD.md`.
- Motor: GameMaker Studio 2, YYC (codigo nativo x86, sin bytecode); se recompila estaticamente a C.

## Vita
- Consola del proyecto: la indicada en `tools/local.env` (`VITA_NUM`), reservada con `../_VitaComun/herramientas/vita/vita_reserva.sh`. IP y datos de consolas: solo en archivos locales, nunca en el repo.
- Antes de instalar: `tools/va.sh system snapshot` (mirar `ip_address` y `foreground`) y que no haya otro cliente (`pgrep -af vita_agent.py` en WSL).
- Title ID: FAETRUN01. Datos en la consola: `ux0:data/faetactics/`.

## Reglas del encargo
- **Conversión de archivos**: la hace el VPK o la propia Vita a partir de los originales copiados tal cual (caché en la consola); ningún conversor de PC cuyo resultado vaya a la Vita o al VPK. Excepción: el código traducido (VPK personal). Ver `../_VitaComun/conocimiento/16_CONVERTIDOR_EN_PC.md`.
- Lo más fiel posible al original; 60 fps; RAM < 381 MiB (DMR), VRAM < 112 MiB, informadas en cada build; audio < 1 ms por frame.
- Relojes 500/222 MHz: los sube el usuario (avisar de calor y desgaste). 4 núcleos con CapUnlocker.
- Logs de rendimiento y error con `[CPU-bound]`/`[GPU-bound]`/`[VMEM-bound]`/`[RAM-bound]`/`[bandwidth-bound]` y la causa.
- Nunca decir "funciona" sin haberlo visto en la Vita; lista ✅/🖥️/⬜ en el roadmap.
- Pedir permiso antes de descargar (nombre, origen, tamaño), antes de commit/push y antes de tocar `ur0:tai/config.txt`.
