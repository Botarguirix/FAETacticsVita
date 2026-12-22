#!/bin/bash
# Desensambla todo .text de fae_tactics.exe en WSL (~/fae, fuera del repo).
set -eu
SRC=${1:-"/mnt/c/Program Files (x86)/Steam/steamapps/common/Fae Tactics/fae_tactics.exe"}
F=~/fae; mkdir -p $F; cp "$SRC" $F/fae.exe
echo "a96b5ffd8d098cac84ae6a44bff1a1db8a09be8b08de5b697877f5722373313e  $F/fae.exe" | sha256sum -c
nice objdump -d -M intel --no-show-raw-insn -j .text $F/fae.exe | grep -E '^ +[0-9a-f]+:' > $F/zdis_all.txt
wc -l $F/zdis_all.txt
