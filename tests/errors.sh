#!/bin/sh
# 手続きと局所変数の誤りを、行番号付きで見つけ、何も出力しないことを確かめる。使い方: tests/errors.sh
D=$(cd "$(dirname "$0")/.." && pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT; n=0; ng=0
bad(){ # 行番号 文面の一部 ソース（\n で改行） [ターゲット]
  printf "$3\n" > "$W/t.sx"; rm -f "$W/o"; n=$((n+1))
  if "$D/saxx" "$D/syntax/struct.syn" "${4:-$D/target/x86_64.tgt}" "$W/t.sx" -o "$W/o" 2> "$W/e" || [ -e "$W/o" ] || ! grep -q "t.sx:$1: error: .*$2" "$W/e"; then
    echo "NG: $3"; cat "$W/e"; ng=1; fi
}
bad 1 '閉じていません'   'proc f(a)\nreturn a'
bad 2 'の中に手続き'     'proc f()\nproc g()\nendp\nendp'
bad 2 '中に書けません'   'if rax == 0\nproc f()\nendp\nendif'
bad 1 'レジスタの名前'   'proc f(rax)\nendp'
bad 1 'レジスタの名前'   'proc f(EBX)\nendp'
grep -v '^\.stackargs' "$D/target/x86_64.tgt" > "$W/s.tgt"
bad 1 '宣言済み'         'proc f(a, a)\nendp'
bad 1 '引数が多すぎ'     'proc f(a, b, c, d, e, g, h)\nendp' "$W/s.tgt"
bad 1 '空の項目'         'proc f(a, , b)\nendp'
bad 1 '名前にできません' 'proc f(1a)\nendp'
bad 1 '名前にできません' 'proc f+(a)\nendp'
bad 1 '手続きの名前にできません' 'proc rax()\nendp'
bad 2 '宣言済み'         'proc f(a)\nlocal a\nendp'
bad 2 '1 以上の数'       'proc f()\nlocal b[0]\nendp'
bad 2 '1 以上の数'       'proc f()\nlocal b[x]\nendp'
bad 2 '名前がありません' 'proc f()\nlocal\nendp'
bad 1 '手続きの中'       'local a'
bad 1 '手続きの中'       'uses rbx'
bad 1 'の中ではありません' 'return rax'
bad 1 '始まりがありません' 'endp'
bad 2 'レジスタの名前ではありません' 'proc f()\nuses foo\nendp'
bad 2 '戻り値のレジスタ' 'proc f()\nuses eax\nendp'
bad 1 '引数が多すぎ'     'call f(1, 2, 3, 4, 5, 6, 7)' "$W/s.tgt"
# スタックで渡す引数
bad 1 '宣言済み'         'proc f(a, b, c, d, e, g, a)\nendp'
bad 1 'が動くので'       'call f(1, 2, 3, 4, 5, 6, [rsp+8])'
bad 1 'が動くので'       'call f(rsp, 2, 3, 4, 5, 6, 7)'
bad 1 '幅が足りません'   'call f(1, 2, 3, 4, 5, 6, eax)'
bad 1 '作業用レジスタ'   'call f(1, 2, 3, 4, 5, 6, r11)'
bad 3 '300 は u8 に入りません' 'proc f(a, b, c, d, e, g, h: u8)\nendp\ncall f(1, 2, 3, 4, 5, 6, 300)'
bad 3 '引数は 7 個です'  'proc f(a, b, c, d, e, g, h: u8)\nendp\ncall f(1, 2, 3, 4, 5, 6)'
grep -v '^arg ' "$D/target/x86_64.tgt" > "$W/a.tgt"
bad 1 '規則がありません' 'call f(1, 2, 3, 4, 5, 6, 7)' "$W/a.tgt"
bad 1 '間接呼び出し'     'call rax(1)'
bad 1 '作業用レジスタ'   'call f(r10)'
bad 1 '幅が足りません'   'call f(eax)'
bad 2 '作業用レジスタ'   'proc f(a)\nif r10 > a\nendif\nendp'
bad 2 '作業用レジスタ'   'proc f(a)\nreturn r11d\nendp'
bad 2 '幅が足りません'   'proc f(a)\nif a > ecx\nendif\nendp'
bad 2 '幅が足りません'   'proc f(a)\nfor a = ecx to 5\nnext\nendp'
bad 2 '式の中'           'proc f(a)\nmov rax, [a+8]\nendp'
bad 2 '式の中'           'proc f(a)\nmov rax, a+8\nendp'
bad 2 '式の中'           'proc f(a)\nif [a+8] == 1\nendif\nendp'
bad 2 'という変数はありません' 'proc f(a)\naddr rax = zz\nendp'
bad 2 '合いません'       'proc f(a)\nendif\nendp'
bad 3 '届く範囲の外' 'proc f()\nlocal b[300], c\nld t0, c\nendp' "$D/target/riscv64.tgt"
# 型
bad 1 "'u7' という型はありません" 'proc f(a: u7)\nendp'
bad 1 "'u7' という型はありません" 'proc f(): u7\nendp'
bad 2 "という型はありません" 'proc f()\nlocal a:\nendp'
bad 2 '300 は u8 に入りません' 'proc f(a: u8)\nlet a = 300\nendp'
bad 2 'に入りません' 'proc f(a: s8)\nif a == 200\nendif\nendp'
bad 2 'に入りません' 'proc f(a: u8)\nfor a = 0 to 256\nnext\nendp'
bad 3 'に入りません' 'proc f(a: u8)\nswitch a\ncase -1\nendsw\nendp'
bad 2 '負の数' 'proc f(a: u64)\nif a > -1\nendif\nendp'
bad 2 'に入りません' 'proc f(): u8\nreturn 256\nendp'
bad 2 '符号の有無' 'proc f(a: u64, b: s32)\nif a < b\nendif\nendp'
bad 2 '番地が入りません' 'proc f(a: u32)\naddr a = a\nendp'
bad 2 '1 バイト）ですが、この命令は 8 バイト' 'proc f(a: u8)\nmov rax, a\nendp'
bad 2 '4 バイト）ですが、この命令は 1 バイト' 'proc f(a: u32)\nmov byte a, 1\nendp'
bad 2 '分かりません' 'proc f(a: u8)\npush a\nendp'
bad 2 'この命令は 8 バイト' 'proc f(a: s32)\nld t0, a\nendp' "$D/target/riscv64.tgt"
bad 2 'この命令は 4 バイト' 'proc f(a: s64)\nldr w9, a\nendp' "$D/target/aarch64.tgt"
bad 3 'に入りません' 'proc f(a: u8)\nendp\ncall f(256)'
bad 1 'に入りません' 'call f(-1)\nproc f(a: u8)\nendp'
bad 1 '引数は 1 個です' 'call f()\nproc f(a: u8)\nendp'
bad 3 '番地なので' 'proc f(a: u8)\nlocal b\ncall f(&b)\nendp'
grep -v '^load\.u8' "$D/target/riscv64.tgt" > "$W/m.tgt"
bad 2 "'load.u8' の規則" 'proc f(a: u8)\nreturn a\nendp' "$W/m.tgt"
grep -v '^\.frame' "$D/target/x86_64.tgt" > "$W/n.tgt"
bad 1 '\.frame'          'proc f()\nendp' "$W/n.tgt"
[ $ng = 0 ] && echo "OK 誤りの検出 $n 件"; exit $ng
