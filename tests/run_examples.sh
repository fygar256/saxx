#!/bin/sh
# 例題を翻訳し、axx で組み、実行して終了コードを確かめる
# 使い方: tests/run_examples.sh <axx のディレクトリ>
A=${1:?axx のディレクトリを指定してください}; D=$(cd "$(dirname "$0")/.." && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
ng=0
run(){ # 名前 構文 ソース 期待値
  case $1 in x86_64|aarch64) P=$1;; *) P=riscv64full;; esac
  "$D/saxx" "$D/syntax/$2" "$D/target/$1.tgt" "$3" -o "$W/t.s" && "$A/caxx" "$A/patfile/$P.axx" "$W/t.s" -o "$W/t.o" 2>/dev/null || { echo "NG $3"; ng=1; return; }
  if [ "$1" = x86_64 ]; then ld "$W/t.o" -o "$W/t"; "$W/t"
  elif [ "$1" = aarch64 ]; then ld.lld -m aarch64linux -static -e _start "$W/t.o" -o "$W/t"; qemu-aarch64-static "$W/t"
  else ld.lld -m elf64lriscv -static -e _start "$W/t.o" -o "$W/t"; qemu-riscv64-static "$W/t"; fi
  r=$?; if [ $r = "$4" ]; then echo "OK $(basename "$3") -> $r"; else echo "NG $3 -> $r（期待 $4）"; ng=1; fi
}
run x86_64  struct.syn "$D/examples/count_x86.sx" 41
run riscv64 struct.syn "$D/examples/count_rv64.sx" 41
run x86_64  clike.syn  "$D/examples/count_x86.c.sx" 41
run riscv64 hla.syn    "$D/examples/count_rv64.hla.sx" 41
run x86_64  struct.syn "$A/asmsrc/sample.sx" 163
run x86_64  struct.syn "$D/examples/forlimit_x86.sx" 16
run aarch64 struct.syn "$D/examples/count_a64.sx" 41
run riscv64_far struct.syn "$D/examples/count_rv64.sx" 41
# 手続きと局所変数
run x86_64  struct.syn "$D/examples/proc_x86.sx" 215
run x86_64  clike.syn  "$D/examples/proc_x86.c.sx" 129
run riscv64 struct.syn "$D/examples/proc_rv64.sx" 215
run riscv64_far struct.syn "$D/examples/proc_rv64.sx" 215
run aarch64 struct.syn "$D/examples/proc_a64.sx" 215
# スタックで渡す引数
run x86_64  struct.syn "$D/examples/stackargs_x86.sx" 138
run riscv64 struct.syn "$D/examples/stackargs_rv64.sx" 138
run riscv64_far struct.syn "$D/examples/stackargs_rv64.sx" 138
run aarch64 struct.syn "$D/examples/stackargs_a64.sx" 138
# 型
run x86_64  struct.syn "$D/examples/types_x86.sx" 107
run x86_64  clike.syn  "$D/examples/types_x86.c.sx" 128
run riscv64 struct.syn "$D/examples/types_rv64.sx" 49
run riscv64_far struct.syn "$D/examples/types_rv64.sx" 49
run aarch64 struct.syn "$D/examples/types_a64.sx" 49
# 本体が 8KB ある FOR（riscv64.tgt の条件分岐では届かない距離）
{ printf '.global _start\n.section .text\n_start:\n\tli s1, 0\n\tfor s0 = 1 to 3\n'
  i=0; while [ $i -lt 2000 ]; do printf '\tadd s2, s2, s3\n'; i=$((i+1)); done
  printf '\taddi s1, s1, 1\n\tnext\n\tmv a0, s1\n\tli a7, 93\n\tecall\n.endsection\n'; } > "$W/far.sx"
run riscv64_far struct.syn "$W/far.sx" 3
exit $ng
