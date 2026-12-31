# HLA のソースを saxx で組む

```
HLA のソース ─ hla2sx.py ─ saxx（hla.syn・x86_64.tgt）─ axx ─ ELF（Linux x86-64）
```

```sh
AXX=<axx のディレクトリ> hla/hlasx hello.hla hello && ./hello
```

**HLA の言語の中核に対応した版で、HLA の全体ではありません。** 未対応の書き方は、読み飛ばさず行番号付きの誤りにします。
仕様は HLA Reference Manual に合わせました。本物の HLA コンパイラの出力との比較はしていません。

## 対応しているもの

| 分野 | 内容 |
|---|---|
| 構成 | `program`、`#include`（標準の名前だけ）、`//` と `/* */`、大小の区別なし、自由な改行 |
| 定数 | `$hex` `%2進` `_`区切り、文字、`#13`、文字列の連結、定数式（`div` `mod` `@size` など） |
| 宣言 | `const` `val` `type`（別名）`static` `readonly` `storage` `var`、配列、`dup`、`string`、`pointer to` |
| 手続き | 値・`var`・型なし `var`・`in レジスタ`、`@pascal` `@cdecl` `@stdcall`、`@noframe` `@returns` `@forward`、再帰、入れ子 |
| 制御 | `if` `while` `repeat` `for` `forever` `break(if)` `continue(if)` `begin/exit/exitif` `jt/jf` `switch` |
| 条件 | 型による符号の区別、`(type t x)`、`in` / `not in`、文字集合の定数、`@c` などのフラグ、`#{ }#`、`&&` `\|\|` `!` |
| 命令 | `mov(元, 先)` の順、命令の合成 `mov( mov(0,eax), ebx )`、整数・シフト・スタック・文字列・`setcc`・`cmovcc` |
| 出力 | `stdout.put` `puts` `newln` `putc` `puti*` `putu*` `puth*`、`os.exitp` |

## まだのもの

- `record` `union` `class`、マクロと `#if` などのコンパイル時言語、`try/raise`、`foreach`、`unit`
- 実数・FPU・MMX/SSE、`cset` 型の変数、`thunk`、`valres/result/name/lazy` の引数
- `while` の `welse`、外側の手続きの局所変数（display）、標準ライブラリの残り（`stdin` など）、`stdout.put` の桁数

## 本物の HLA と違う所

- 出力は 64 ビットの ELF です。スタックを 4GB より下に取り、push・pop・call・ret を 4 バイト単位で書くので、
  `[ebp+8]` などの配置は IA-32 と同じです。命令の長さと速さは同じになりません。
- 途中の値に r10〜r15 を使います。HLA のレジスタとフラグは壊しません。
- 改行 `nl` は LF です。

## 試験

`hla/tests/run.sh <axx>`（例題 4 本）、`hla/tests/errors.sh`（誤りの検出）、`AXX=<axx> hla/tests/randhla.py 種 個数`（条件式を Python の計算と比較）
