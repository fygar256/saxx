# saxx — 構造化アセンブリ → 命令形アセンブリの汎用翻訳器（試作）

構文も CPU も本体に持たず、どちらもテキストの宣言で与えます。出力は axx の記法のアセンブリです。

```
構造化ソース ─ saxx ─ 命令形アセンブリ ─ axx ─ ELF
        構文.syn ┘ └ ターゲット.tgt
```

構文 M 種 × CPU N 種を、M＋N 本のファイルで済ませます。再ビルドは要りません。
yacc と lex は、宣言ファイルを読む所にだけ使っています（`decl.y`・`decl.l`）。

## 使い方

```sh
make                      # bison・flex・C コンパイラが要る
./saxx syntax/struct.syn target/x86_64.tgt examples/count_x86.sx -o out.s
caxx patfile/x86_64.axx out.s -o out.o && ld out.o -o out && ./out; echo $?     # 41
```

`-l` で、出した命令の前に元の行番号と綴りを注釈で入れます。誤りがあれば何も出力しません。

## 構文ファイル（.syn）

```
.op 2 and "&&"                      /* 優先順位（大きいほど強い）・演算・綴り */
.block if                           /* 名前の後ろに印を並べられる（.block while loop brk） */
open  IF !Cc      :: unless c goto next
many  ELSEIF !Cc  :: goto end ; next: ; unless c goto next
opt   ELSE        :: goto end ; next:
close ENDIF       :: next: ; end:
.endblock
stmt BREAK        :: goto brk.end   /* 印 brk のある、いちばん内側のブロックの end */
```

- パターンは axx と同じく、大文字が文字（ソースの大小は問わない）、`!x` がオペランド、`!Cx` が条件です。
- 行の役割は `open`・`many`（0 回以上）・`opt`（0〜1 回）・`close`。**書いた順が、許される並び**になります。
- 動作は `ラベル:`、`goto L`、`if 条件 goto L`、`unless 条件 goto L`、`x := y`、`x := y + z`、`x := y - z`。
- 捕捉した値は、ブロックを閉じるまで残ります（`NEXT` の行で `FOR` の `i` が使える）。
- 複数の行で置かれるラベル（上の `next`）は、置くたびに新しい名前になります。
- 演算は `eq ne lt le gt ge ltu leu gtu geu or and not`。`text` はオペランドの一部として読む綴り（`<<` など）です。

## ターゲットファイル（.tgt）

```
if lt a,b goto l  :: "blt {{a}}, {{b}}, {{l}}"
if lt a,#b goto l :: "li t6, {{b}}" "blt {{a}}, t6, {{l}}"
if lt a,0 goto l  :: "blt {{a}}, zero, {{l}}"
```

- `#b[0:4095]` は、その範囲の数だけに当たります（両端を含む）。ただの `#b` より具体的で、値は 10 進に直して書きます。
- `{{.skip}}` は、規則を使うたびに新しくなるその場限りのラベルです（`"{{.skip}}:"` で置く）。
- `#b` は数、`0` はその数だけ、同じ名前は同じオペランドだけに当たります（`add x,x,1 :: "inc {{x}}"`）。
- axx と同じく、書いた順によらず**最も具体的な規則**を選びます。
- 規則の無い比較は、左右を入れ替えた規則を探します（RISC-V は `gt`・`le` を書いていません）。
- `.scratch t6` は規則が使う作業用レジスタです。構造化構文に書くと誤りにします。

## 手続きと局所変数

```
proc fib(n)
	local a, b
	if n < 2
	  return n
	endif
	mov rax, n		; 普通の命令にも変数を名前で書ける
	dec rax
	call fib(rax) -> a
	mov rax, n
	sub rax, 2
	call fib(rax) -> b
	mov rax, a
	add rax, b
	return rax
endp
```

| 書き方 | 意味 |
|---|---|
| `PROC f(a, b)` … `ENDP` | 手続き。引数も変数として使える |
| `LOCAL x, buf[8]` | 局所変数。1 つが 1 語（8 バイト）で、`buf[8]` は 8 語。初期値は不定 |
| `USES rbx` | 手続きの終わりで元に戻すレジスタ。`PROC` のすぐ後に書く |
| `RETURN`・`RETURN x` | 戻る |
| `CALL f(x, 5, &buf)`・`CALL f(x) -> y` | 呼び出し。`&buf` は番地、`-> y` は戻り値の行き先 |
| `ADDR x = buf` | 変数の番地 |

- 引数は同時に移すので、`CALL f(rsi, rdi)` のような入れ替えも正しく動きます。
- 変数は再帰の呼び出しごとに別です。条件・`FOR`・`SWITCH`・`RETURN` にも書けます。
- 変数名はオペランド全体に書きます。式の中では、フレームでの位置になる `buf.ofs` を使います（x86_64 なら `[rbp+rcx*8+buf.ofs]`）。
- 名前の大小は区別します。レジスタと同じ名前は付けられません。
- 呼び出すと、規約で保存されないレジスタ（x86_64 の `rcx` など）は壊れます。残したい値は変数に入れます。
- 構造化構文で変数を使うと `.temp` のレジスタ（x86_64 は `r10` `r11`、RISC-V は `t4` `t5`、AArch64 は `x15` `x17`）を壊します。
- 括弧の無い `call f` は、これまでどおり普通の命令です。

構文ファイルには動作 `enter 名前 引数`・`leave`・`local 並び`・`save 並び`・`call 名前 引数`・`addr x 変数` と、
空でもよいカンマ区切りの並び `!Lx`、戻り値のレジスタ `result` を足しました。

ターゲットファイルでは、呼び出し規約とフレームの形を宣言します。書かなければ、手続きを使った行だけが誤りになります。

```
.reg rax : eax ax al ah        /* 同じレジスタの名前。':' の後ろは幅の狭い名前 */
.args rdi rsi rdx rcx r8 r9    /* 引数のレジスタ */
.result rax                    /* 戻り値 */
.temp r10 r11                  /* 変数を読むための作業用（2 個以上） */
.frame down 0                  /* 変数の並ぶ向き（down・up）と、基準から最初の変数までの距離 */
.word 8                        /* 1 語のバイト数。省くと 8 */
.align 16                      /* フレームの大きさをそろえる単位。省くと 16 */

enter #n :: "push rbp" "mov rbp, rsp" "sub rsp, {{n}}"
leave #n :: "leave" "ret"
call  l  :: "call {{l}}"
var   #o :: "[rbp{{o}}]"       /* 変数の場所の綴り */
load  r,v  :: "mov {{r}}, {{v}}"
store r,v  :: "mov {{v}}, {{r}}"
addr  r,#o :: "lea {{r}}, [rbp{{o}}]"
```

## この版で加えたこと

- 手続きと局所変数（`struct.syn`・`clike.syn` と 4 つのターゲット）。

- `FOR` の上限に型の最大値が使えます。`DOWNTO` も足しました。抜けた後の `i` は `b + 1` ではなく `b` です。
- `target/aarch64.tgt`（AArch64）と `target/riscv64_far.tgt`（条件分岐が約 ±1MB まで届く版）。
- 規則の `#b[下限:上限]` と `{{.名前}}`。RISC-V の `addi` に入らない数は `li` を経由します。
- 文字定数（`'A'`・`'\n'`）を数として扱い、`')'` や `'<'` の中の記号を括弧や演算子と読みません。
- `0X10` と、2^63 以上の数（`0xFFFFFFFFFFFFFFFF` など）を数として読みます。
- 規則のオペランドに `"@c"` のような決まった綴り、構文の動作に `goto $l`（捕捉した綴りへ跳ぶ）を書けます。
- `hla/`：HLA のソースを直接組むための前処理器。対応の範囲は `hla/README.md` にあります。
- 作業用レジスタの検査で大小を区別せず、別名（`x31`）も見ます。
- x86_64 で `x := y + x`・`x := y - x` の形でも `x` を壊しません。

## 確かめたこと

- `tests/run_examples.sh <axx>`：例題 14 本を組んで実行し、終了コードが期待どおり
- `tests/randcond.py <axx> x86|rv|rvfar|a64 種 個数`：ランダムな条件式の真偽を、Python の計算と実行結果で比較。
  4 つのターゲットで各 300 個が一致（x86_64 以外は qemu）
- `tests/randproc.py <axx> x86|rv|rvfar|a64 種 個数`：ランダムな手続きで、引数の入れ替え・変数を含む条件・`FOR`・
  レジスタの保存・大きいフレームを Python の計算と比較。4 つのターゲットで各 1,500 個が一致
- `tests/errors.sh`：手続きと局所変数の誤りの検出 36 件
- `hla/tests/`：例題 4 本、誤りの検出 35 件、ランダムな HLA の条件式 1,000 個が一致

## 制限

- 1 文は 1 行です。複数行に広がる文は読めません。
- 型・例外はありません。局所変数は 1 語（8 バイト）の整数だけです。
- 引数はレジスタで渡せる数まで（x86_64 は 6 個、RISC-V と AArch64 は 8 個）。スタックで渡す引数、入れ子の手続きはありません。
- 命令で直接読み書きできる変数は、RISC-V で約 2KB、AArch64 で約 32KB まで。それより遠い変数は番地を取って使います。
- 分岐の届く範囲を見ません。RISC-V の条件分岐（約 ±4KB）を超えると、axx かリンカの誤りになります。遠い分岐には `riscv64_far.tgt` を使います。
- 遅延スロットのある CPU（MIPS・SPARC）は、規則に `nop` を書く想定ですが、試していません。
- 括弧の中に演算子が無い `(x)` は、Z80 の `(hl)` のようなオペランドとして残します（`!(x)` は別）。
- `.equ` の名前は数と見分けられません。RISC-V で数との比較に使うときは、先にレジスタへ入れます。
- 形の合わない構造化構文は、普通の命令と同じく素通しになり、axx の側で誤りになります。
