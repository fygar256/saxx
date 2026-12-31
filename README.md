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

- `#b` は数、`0` はその数だけ、同じ名前は同じオペランドだけに当たります（`add x,x,1 :: "inc {{x}}"`）。
- axx と同じく、書いた順によらず**最も具体的な規則**を選びます。
- 規則の無い比較は、左右を入れ替えた規則を探します（RISC-V は `gt`・`le` を書いていません）。
- `.scratch t6` は規則が使う作業用レジスタです。構造化構文に書くと誤りにします。

## 確かめたこと

- `tests/run_examples.sh <axx>`：例題 4 本と axx の `sample.sx` を組んで実行し、終了コードが期待どおり
- `tests/randcond.py <axx> x86|rv 種 個数`：ランダムな条件式の真偽を、Python の計算と実行結果で比較。
  x86_64 と RISC-V で各 1,000 個が一致（RISC-V は qemu）

## 制限

- 1 文は 1 行です。複数行に広がる文は読めません。
- 手続き・局所変数・型・例外はありません。`hla.syn` は HLA の制御構文の綴りをまねたもので、HLA ではありません。
- 分岐の届く範囲を見ません。RISC-V の条件分岐（約 ±4KB）を超えると、axx かリンカの誤りになります。
- 遅延スロットのある CPU（MIPS・SPARC）は、規則に `nop` を書く想定ですが、試していません。
- 括弧の中に演算子が無い `(x)` は、Z80 の `(hl)` のようなオペランドとして残します（`!(x)` は別）。
- `.equ` の名前は数と見分けられません。RISC-V で数との比較に使うときは、先にレジスタへ入れます。
- `FOR` の上限に、その型の最大値は使えません（増やすと回り込むため）。
- 形の合わない構造化構文は、普通の命令と同じく素通しになり、axx の側で誤りになります。
