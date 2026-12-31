#!/bin/sh
# 例題を翻訳し、axx で組み、実行して終了コードを確かめる
# 使い方: tests/run_examples.sh <axx のディレクトリ>
A=${1:?axx のディレクトリを指定してください}; D=$(cd "$(dirname "$0")/.." && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
ng=0
run(){ # 名前 構文 ソース 期待値
  if [ "$1" = x86_64 ]; then P=x86_64; else P=riscv64full; fi
  "$D/saxx" "$D/syntax/$2" "$D/target/$1.tgt" "$3" -o "$W/t.s" && "$A/caxx" "$A/patfile/$P.axx" "$W/t.s" -o "$W/t.o" 2>/dev/null || { echo "NG $3"; ng=1; return; }
  if [ "$1" = x86_64 ]; then ld "$W/t.o" -o "$W/t"; "$W/t"; else ld.lld -m elf64lriscv -static -e _start "$W/t.o" -o "$W/t"; qemu-riscv64-static "$W/t"; fi
  r=$?; if [ $r = "$4" ]; then echo "OK $(basename "$3") -> $r"; else echo "NG $3 -> $r（期待 $4）"; ng=1; fi
}
run x86_64  struct.syn "$D/examples/count_x86.sx" 41
run riscv64 struct.syn "$D/examples/count_rv64.sx" 41
run x86_64  clike.syn  "$D/examples/count_x86.c.sx" 41
run riscv64 hla.syn    "$D/examples/count_rv64.hla.sx" 41
run x86_64  struct.syn "$A/asmsrc/sample.sx" 163
exit $ng
