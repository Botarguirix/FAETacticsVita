#!/bin/bash
# Deja que la capa nativa sustituya funciones del juego ya traducidas: en una COPIA del .c que define cada f_XXXX se llama
# orig_XXXX a la definicion y se recompila (los objetos originales no se tocan). No vale con renombrar el simbolo en el .o:
# las llamadas desde el mismo archivo seguirian yendo a la original.
# Uso: engine_over.sh "<gcc con sus opciones>" <carpeta de .c> <lista de .o> <salida> funciones...
set -eu
CC=$1; C=$2; L=$3; OUT=$4; shift 4; mkdir -p "$OUT"; rm -f "$OUT"/*.o "$OUT"/*.txt "$OUT"/*.c
for a in "$@"; do
  c=$(grep -lE "^uint64_t f_$a\(uint32_t esp.*\{" "$C"/*.c | head -1); [ -n "$c" ] || { echo "error: no encuentro f_$a"; exit 1; }
  b=$(basename "$c"); [ -e "$OUT/$b" ] || cp "$c" "$OUT/$b"
  sed -i -E "s/^uint64_t f_$a(\(uint32_t esp.*\{)/uint64_t orig_$a\1/" "$OUT/$b"
done
for c in "$OUT"/*.c; do b=$(basename "$c" .c); grep -q "/$b\.o\$" "$L"; $CC -I "$C" -c "$c" -o "$OUT/$b.o" & done
for j in $(jobs -p); do wait "$j"; done
for c in "$OUT"/*.c; do b=$(basename "$c" .c); sed -i "s#^.*/$b\.o\$#$OUT/$b.o#" "$L"; done
echo "funciones del motor sustituidas: $# en $(ls "$OUT"/*.o | wc -l) objetos"
