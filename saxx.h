/* saxx.h -- 構造化アセンブリ → 命令形アセンブリの汎用翻訳器（試作）の共通の型 */
#ifndef SAXX_H
#define SAXX_H

/* 比較は CPU にも構文にもよらない 10 種。OP_OR から後ろは条件の組み立て用。 */
enum { OP_EQ, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE, OP_LTU, OP_LEU, OP_GTU, OP_GEU,
       OP_OR, OP_AND, OP_NOT, OP_TEXT };

typedef struct StrList { char *s; struct StrList *next; } StrList;

/* ---- 構文ファイル ---- */
typedef struct LabelRef { char *tag; char *name; } LabelRef;        /* tag は NULL か "loop" など。"$" なら捕捉した綴り */

enum { ACT_LABEL, ACT_GOTO, ACT_IF, ACT_UNLESS, ACT_SET, ACT_ADD, ACT_SUB,
       ACT_ENTER, ACT_LEAVE, ACT_LOCAL, ACT_SAVE, ACT_CALL, ACT_ADDR, ACT_RETURNS };     /* 手続きと局所変数 */
typedef struct Action {
    int kind;
    LabelRef lab;           /* LABEL GOTO IF UNLESS */
    char *cond;             /* IF UNLESS: 条件の綴り */
    char *x, *y, *z;        /* SET ADD SUB。手続きの動作では x y だけ */
    struct Action *next;
} Action;

enum { EL_LIT, EL_SPACE, EL_OPERAND, EL_COND, EL_LIST };  /* LIST: 空でもよい、カンマ区切りの並び */
typedef struct { int kind; char ch; char *name; } Elem;

enum { ROLE_OPEN, ROLE_MANY, ROLE_OPT, ROLE_CLOSE, ROLE_STMT };
typedef struct Clause {
    int role, index;        /* index: ブロックの中で何番目の行か */
    char *text;             /* パターンの綴り（診断用） */
    Elem *el; int nel, ncap, nlit;
    Action *act;
    struct Block *blk;      /* stmt なら NULL */
    int line;
    struct Clause *next;
} Clause;

typedef struct Block { char *name; StrList *tags; Clause *clauses; int line; } Block;

/* ---- ターゲットファイル ---- */
enum { RO_VAR, RO_IMM, RO_NUM, RO_TEXT };   /* TEXT: "@c" のような、その綴りだけ */
typedef struct { int kind; char *name; long long num, lo, hi; } RuleOpnd;   /* lo hi: #b[lo:hi] の範囲（両端を含む） */
enum { RU_LABEL, RU_GOTO, RU_IF, RU_SET, RU_ADD, RU_SUB,
       RU_ENTER, RU_LEAVE, RU_CALL, RU_VAR, RU_LOAD, RU_STORE, RU_ADDR,
       RU_ARGS, RU_UNARGS, RU_ARG, RU_REF };        /* スタックで渡す引数 */
typedef struct Rule {
    int kind, op, nopnd;
    RuleOpnd o[3];
    char *lab;
    StrList *types;         /* load.u8 のように書いた型。NULL なら型によらない */
    StrList *out;
    struct Rule *next;
} Rule;

/* ---- 宣言の読み取り（decl.y）が呼ぶ関数（saxx.c） ---- */
extern const char *decl_file;
extern int decl_line, decl_errors;
int  decl_parse(const char *path);
void decl_error(int line, const char *fmt, ...);
void *xalloc(unsigned long n);
char *xstrdup(const char *s);
StrList *str_append(StrList *l, char *s);

void add_op(int level, const char *name, char *spell);
void set_comment(char *s);
void set_prefix(char *s);
void set_scratch(StrList *l);
void set_temp(StrList *l);
void set_saved(StrList *l);
void set_args(StrList *l);
void set_stackargs(const char *base, const char *step, char *sp, const char *mode);
void set_result(char *s);
void set_frame(const char *dir, const char *base);
void set_word(const char *s);
void set_align(const char *s);
void add_reg(StrList *full, StrList *part);
void add_type(char *name, const char *size, const char *sign);
void add_access(const char *size, StrList *words);
void set_width(StrList *l);
void set_imm(const char *lo, const char *hi);
void rule_types(StrList *types);
Action *named_action(char *name, StrList *args);
void begin_block(char *name, StrList *tags);
void end_block(void);
void add_clause(int role, char *pattern, Action *act, int line);
void add_rule(int kind, const char *op, int n, RuleOpnd *o, char *lab, StrList *out);
#endif
