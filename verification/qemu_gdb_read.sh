#!/bin/bash
# usage: qrun.sh elf var1 var2 ...
elf=$1; shift
port=$((20000 + RANDOM % 20000))
qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -monitor none -serial null -kernel "$elf" -gdb tcp::$port > /tmp/q_$port.log 2>&1 &
qp=$!
sleep ${QSLEEP:-3}
args=(-batch -ex "set pagination off" -ex "target remote :$port")
for v in "$@"; do args+=(-ex "printf \"$v=%d\\n\", $v"); done
timeout 20 gdb-multiarch "$elf" "${args[@]}" 2>&1 | grep "=" | grep -v "^warning"
kill $qp 2>/dev/null; wait $qp 2>/dev/null
