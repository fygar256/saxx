#!/bin/sh
# .saved の警告（出力は止めない）と、宣言の誤りを確かめる。使い方: tests/saved.sh
D=$(cd "$(dirname "$0")/.." && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; n=0; ng=0
warn(){ # 警告の「行:レジスタ」の並び（無ければ空） ソース（\n で改行） [ターゲット]
  T="$D/target/${3:-x86_64}.tgt"; printf "$2\n" > "$W/t.sx"; n=$((n+1)); rm -f "$W/o" "$W/p"
  "$D/saxx" "$D/syntax/struct.syn" "$T" "$W/t.sx" -o "$W/o" 2> "$W/e"; r=$?
  g=$(sed -n "s/.*t\.sx:\([0-9]*\): warning: 手続き '[^']*' は '\([^']*\)'.*/\1:\2/p" "$W/e" | tr '\n' ' ')
  grep -v '^\.saved' "$T" > "$W/n.tgt"; "$D/saxx" "$D/syntax/struct.syn" "$W/n.tgt" "$W/t.sx" -o "$W/p" 2> "$W/q"
  if [ $r != 0 ] || [ "$g" != "${1:+$1 }" ] || [ -s "$W/q" ] || ! cmp -s "$W/o" "$W/p"; then echo "NG: $2 -> $g"; cat "$W/e"; ng=1; fi
}
bad(){ # 文面の一部 .saved の行
  n=$((n+1)); { grep -v '^\.saved' "$D/target/x86_64.tgt"; echo "$2"; } > "$W/b.tgt"; echo nop > "$W/t.sx"; rm -f "$W/o"
  if "$D/saxx" "$D/syntax/struct.syn" "$W/b.tgt" "$W/t.sx" -o "$W/o" 2> "$W/e" || [ -e "$W/o" ] || ! grep -q "b.tgt:$(wc -l < "$W/b.tgt"): error: .*$1" "$W/e"; then
    echo "NG: $2"; cat "$W/e"; ng=1; fi
}
warn '2:rbx'       'proc f()\nmov rbx, 1\nmov rbx, 2\nendp'
warn '2:rbx'       'proc f()\nmov BL, 1\nendp'
warn '2:r12 3:rbx' 'proc f()\nmov r12d, 1\nmov rbx, r12\nendp'
warn ''            'proc f()\nuses rbx, r12\nmov ebx, 1\nmov r12, 1\nendp'
warn '3:r12'       'proc f()\nuses rbx\nmov r12, rbx\nendp'
warn '2:rbx'       'proc f()\nmov rbx, 1\nuses rbx\nendp'
warn '2:rbx 5:rbx' 'proc f()\nmov rbx, 1\nendp\nproc g()\nmov rbx, 1\nendp'
warn ''            'mov rbx, 1\nproc f()\nendp\nmov rbx, 1'
warn '3:rbx'       'proc f(a)\nif a > 1\nmov rbx, 1\nendif\nendp'
warn '2:rbx'       'proc f(a)\nfor rbx = 1 to 3\nnext\nendp'
warn '2:rbx'       'proc f()\ncall f() -> rbx\nendp'
warn '2:rbx'       'proc f()\nmov rax, [rbx+8]\nendp'
warn '2:rbx'       'proc f()\nl1: mov rbx, 1\nendp'
warn ''            'proc f()\nmov rax, 1 ; rbx\n.ascii "rbx \\" rbx"\nmov rax, rbp\nmov rcx, r10\nendp'
warn ''            'proc f()\nlocal rbx_a, r12s\nmov rax, rbx_a\nmov rax, r12s\nendp'
for t in riscv64 riscv64_far; do
  warn '2:s1 3:s2' 'proc f()\nli x9, 1\nli s2, 1\nmv t0, s0\nendp' $t
  warn ''          'proc f()\nuses s1\nli s1, 1\nli t0, 1\nendp' $t
done
warn ''            'proc f(a: s8): s8\nlocal b:s8, c[4] : s8\nlet b = a\nreturn b\nendp' riscv64
warn '2:s8'        'proc f(a: s8)\nli s8, 1\nendp' riscv64
warn '2:x19'       'proc f()\nmov w19, #1\nmov x9, x29\nendp' aarch64
warn ''            'proc f()\nuses x19\nmov x19, #1\nendp' aarch64
bad '\.reg で宣言されていません' '.saved rbx foo'
bad '\.result のレジスタ'        '.saved eax'
bad '\.args のレジスタ'          '.saved rbx rdi'
bad '\.temp のレジスタ'          '.saved r10'
[ $ng = 0 ] && echo "OK .saved の検査 $n 件"; exit $ng
