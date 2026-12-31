/*
 * saxx.c -- 構造化アセンブリ → 命令形アセンブリの汎用翻訳器（試作）
 *
 *     saxx [-l] [-o 出力] 構文.syn ターゲット.tgt ソース
 *
 * 本体は構文も CPU も知らない。どちらもファイルの宣言で与える。
 *   1. 宣言を読む（decl.l / decl.y）
 *   2. ソースを 1 行ずつ構文のパターンと照合する。当たらない行は素通し
 *   3. 当たった行の動作（ラベル・goto・条件分岐・代入）を実行する
 *   4. 条件は優先順位の表で木にして、短絡評価の分岐に落とす
 *   5. ターゲットの規則から最も具体的なものを選んで命令を書く
 * どの行も 1 回だけ照合し、有限個の動作を出すので、必ず止まる。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <limits.h>
#include <stdarg.h>
#include <ctype.h>
#include <errno.h>
#include "saxx.h"

/* ================= 共通 ================= */
const char *decl_file; int decl_line, decl_errors;
static const char *src_file; static int src_line, src_errors;

void *xalloc(unsigned long n){
    void *p = calloc(1, n ? n : 1);
    if(!p){ fputs("saxx: メモリが足りません\n", stderr); exit(1); }
    return p;
}
static char *xsub(const char *s, int a, int b){       /* s[a,b) を前後の空白を除いて写す */
    char *r;
    while(a < b && isspace((unsigned char)s[a])) a++;
    while(b > a && isspace((unsigned char)s[b-1])) b--;
    r = xalloc((unsigned long)(b - a) + 1);
    memcpy(r, s + a, (size_t)(b - a));
    return r;
}
char *xstrdup(const char *s){ char *r = xalloc(strlen(s) + 1); strcpy(r, s); return r; }
static char *xfmt(const char *fmt, ...){
    char tmp[1]; char *r; int n; va_list ap;
    va_start(ap, fmt); n = vsnprintf(tmp, 1, fmt, ap); va_end(ap);
    r = xalloc((unsigned long)n + 1);
    va_start(ap, fmt); vsnprintf(r, (size_t)n + 1, fmt, ap); va_end(ap);
    return r;
}
StrList *str_append(StrList *l, char *s){
    StrList *n = xalloc(sizeof *n), *p = l;
    n->s = s;
    if(!l) return n;
    while(p->next) p = p->next;
    p->next = n;
    return l;
}
void decl_error(int line, const char *fmt, ...){
    va_list ap;
    fprintf(stderr, "%s:%d: error: ", decl_file, line);
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fputc('\n', stderr); decl_errors++;
}
static void src_error(int line, const char *fmt, ...){
    va_list ap;
    fprintf(stderr, "%s:%d: error: ", src_file, line);
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
    fputc('\n', stderr); src_errors++;
}
static int isword(int c){ return isalnum(c & 0xff) || (c & 0xff) == '_'; }
static int ci_eq(const char *a, const char *b){
    for(; *a && *b; a++, b++) if(tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}
static int quoted(const char *s, int i){              /* s[i] から文字定数 'x' か '\\x' があれば、その長さ */
    if(s[i] != '\'') return 0;
    if(s[i+1] == '\\') return s[i+2] && s[i+3] == '\'' ? 4 : 0;
    return s[i+1] && s[i+1] != '\'' && s[i+2] == '\'' ? 3 : 0;
}
static int parse_int(const char *s, long long *v){    /* 数か文字定数だけの綴りなら 1 */
    char *e; int q = quoted(s, 0), k, hex;
    if(q && !s[q]){
        if(q == 3){ *v = (unsigned char)s[1]; return 1; }
        switch(s[2]){
        case 'n': *v = '\n'; return 1;  case 't': *v = '\t'; return 1;
        case 'r': *v = '\r'; return 1;  case '0': *v = 0; return 1;
        case '\\': case '\'': case '"': *v = s[2]; return 1;
        default: return 0;
        }
    }
    if(!*s || !(isdigit((unsigned char)*s) || ((*s == '-' || *s == '+') && isdigit((unsigned char)s[1])))) return 0;
    k = *s == '-' || *s == '+'; hex = s[k] == '0' && (s[k+1] == 'x' || s[k+1] == 'X');
    errno = 0; *v = strtoll(s, &e, hex ? 16 : 10);
    if(errno == ERANGE && *s != '-'){                 /* 2^63 以上は 64 ビットの並びとして読む */
        errno = 0; *v = (long long)strtoull(s, &e, hex ? 16 : 10);
    }
    return !*e && !errno;
}

/* ================= 宣言の表 ================= */
typedef struct { int level, op; char *spell; } OpDef;
static OpDef ops[128]; static int nops;
static const char *op_names[] = { "eq","ne","lt","le","gt","ge","ltu","leu","gtu","geu","or","and","not","text" };
static const int op_neg[]    = { OP_NE,OP_EQ,OP_GE,OP_GT,OP_LE,OP_LT,OP_GEU,OP_GTU,OP_LEU,OP_LTU };
static const int op_mirror[] = { OP_EQ,OP_NE,OP_GT,OP_GE,OP_LT,OP_LE,OP_GTU,OP_GEU,OP_LTU,OP_LEU };

static char *comments[2] = { ";", ";" };              /* 0: ソース側、1: 出力側 */
static int reading_target;
static char *prefix = "_S";
static StrList *scratch;
static Clause *all_clauses, *last_clause;
static Rule *rules, *last_rule;
static Block *cur_block;

static int op_code(const char *n){
    int i;
    for(i = 0; i <= OP_TEXT; i++) if(!strcmp(op_names[i], n)) return i;
    return -1;
}
void add_op(int level, const char *name, char *spell){
    int c = op_code(name);
    if(c < 0){ decl_error(decl_line, ".op: '%s' という演算はありません", name); return; }
    if(!*spell || nops == 128){ decl_error(decl_line, ".op: 登録できません"); return; }
    ops[nops].level = level; ops[nops].op = c; ops[nops++].spell = spell;
}
void set_comment(char *s){ comments[reading_target] = s; }
void set_prefix(char *s){ prefix = s; }
void set_scratch(StrList *l){ scratch = l; }
void begin_block(char *name, StrList *tags){
    if(cur_block) decl_error(decl_line, ".block の中に .block は書けません");
    cur_block = xalloc(sizeof *cur_block);
    cur_block->name = name; cur_block->tags = tags; cur_block->line = decl_line;
}
static int count_places(const Block *b, const char *name){   /* ラベルを置く回数（many は 2 回と数える） */
    const Clause *c; const Action *a; int n = 0;
    for(c = b->clauses; c; c = c->next){
        if(c->blk != b) break;
        for(a = c->act; a; a = a->next)
            if(a->kind == ACT_LABEL && !strcmp(a->lab.name, name)) n += c->role == ROLE_MANY ? 2 : 1;
    }
    return n;
}
void end_block(void){
    const Clause *c; const Action *a; int nopen = 0, nclose = 0;
    if(!cur_block){ decl_error(decl_line, ".endblock に合う .block がありません"); return; }
    for(c = cur_block->clauses; c; c = c->next){
        nopen += c->role == ROLE_OPEN; nclose += c->role == ROLE_CLOSE;
        if((c->index == 0) != (c->role == ROLE_OPEN)) decl_error(c->line, "open は最初の行に 1 つだけ書きます");
        if((c->next == NULL) != (c->role == ROLE_CLOSE)) decl_error(c->line, "close は最後の行に 1 つだけ書きます");
        for(a = c->act; a; a = a->next)
            if(a->lab.name && !a->lab.tag && !count_places(cur_block, a->lab.name))
                decl_error(c->line, "ラベル '%s' を置く行がありません", a->lab.name);
    }
    if(!nopen || !nclose) decl_error(cur_block->line, ".block %s: open と close が要ります", cur_block->name);
    cur_block = NULL;
}
static void compile_pattern(Clause *c){
    const char *p = c->text; int n = 0;
    c->el = xalloc((strlen(p) + 1) * sizeof(Elem));
    while(*p){
        Elem *e = &c->el[n];
        if(*p == ' ' || *p == '\t'){
            while(*p == ' ' || *p == '\t') p++;
            e->kind = EL_SPACE; n++; continue;
        }
        if(*p == '!' && (islower((unsigned char)p[1]) || (p[1] == 'C' && islower((unsigned char)p[2])))){
            const char *q;
            e->kind = p[1] == 'C' ? EL_COND : EL_OPERAND;
            p += e->kind == EL_COND ? 2 : 1;
            for(q = p; islower((unsigned char)*q) || isdigit((unsigned char)*q) || *q == '_'; q++) ;
            e->name = xsub(p, 0, (int)(q - p)); p = q; n++; c->ncap++; continue;
        }
        if(*p == '\\' && p[1]) p++;
        else if(islower((unsigned char)*p)) decl_error(c->line, "パターンの小文字 '%c' は変数です。'!' を付けるか、大文字で書きます", *p);
        e->kind = EL_LIT; e->ch = *p++; n++; c->nlit++;
    }
    c->nel = n;
    if(!n || c->el[0].kind != EL_LIT) decl_error(c->line, "パターンは文字で始めます");
}
void add_clause(int role, char *pattern, Action *act, int line){
    Clause *c = xalloc(sizeof *c); const Action *a;
    c->role = role; c->text = pattern; c->act = act; c->line = line;
    compile_pattern(c);
    if(role == ROLE_STMT){
        if(cur_block) decl_error(line, "stmt は .block の外に書きます");
        for(a = act; a; a = a->next)
            if(a->lab.name && !a->lab.tag) decl_error(line, "stmt のラベルは '印.名前' の形で書きます");
    } else if(!cur_block){ decl_error(line, ".block の外です"); return; }
    else {
        const Clause *p; c->blk = cur_block;
        for(p = cur_block->clauses; p; p = p->next) c->index++;
        if(!cur_block->clauses) cur_block->clauses = c;
    }
    if(last_clause) last_clause->next = c; else all_clauses = c;
    last_clause = c;
}
void add_rule(int kind, const char *op, int n, RuleOpnd *o, char *lab, StrList *out){
    Rule *r = xalloc(sizeof *r); int i;
    r->kind = kind; r->nopnd = n; r->lab = lab; r->out = out;
    for(i = 0; i < n; i++) r->o[i] = o[i];
    if(op){ r->op = op_code(op); if(r->op < 0 || r->op >= OP_OR) decl_error(decl_line, "'%s' という比較はありません", op); }
    if(last_rule) last_rule->next = r; else rules = r;
    last_rule = r;
}

/* ================= 出力 ================= */
typedef struct { int is_label; char *text; char *name; } OutItem;
static OutItem *out; static int nout, capout;
static StrList *used;                                 /* 参照されたラベル */
static char *indent = "\t";

static void put(int is_label, char *text, char *name){
    if(nout == capout){ capout = capout ? capout * 2 : 256; out = realloc(out, (size_t)capout * sizeof *out); if(!out) exit(1); }
    out[nout].is_label = is_label; out[nout].text = text; out[nout++].name = name;
}
static int is_used(const char *n){ const StrList *p; for(p = used; p; p = p->next) if(!strcmp(p->s, n)) return 1; return 0; }
static void mark(char *n){ StrList *l; if(is_used(n)) return; l = xalloc(sizeof *l); l->s = n; l->next = used; used = l; }

static int is_ranged(const RuleOpnd *o){ return o->lo != LLONG_MIN || o->hi != LLONG_MAX; }
static int operand_fits(const RuleOpnd *o, const char *s){    /* 合わなければ -1、合えば具体さ */
    long long v;
    if(o->kind == RO_VAR) return 0;
    if(o->kind == RO_TEXT) return ci_eq(o->name, s) ? 5 : -1;
    if(!parse_int(s, &v)) return -1;
    if(o->kind == RO_IMM) return v < o->lo || v > o->hi ? -1 : is_ranged(o) ? 3 : 2;   /* 範囲付きは、ただの #b より具体的 */
    return v == o->num ? 4 : -1;
}
static int rule_score(const Rule *r, char **v){
    int i, j, t, s = 0;
    for(i = 0; i < r->nopnd; i++){
        if((t = operand_fits(&r->o[i], v[i])) < 0) return -1;
        s += t;
        for(j = 0; j < i; j++)                        /* 同じ名前は同じオペランドだけに当たる */
            if(r->o[i].kind < RO_NUM && r->o[j].kind < RO_NUM && !strcmp(r->o[i].name, r->o[j].name)){
                if(!ci_eq(v[i], v[j])) return -1;
                s += 2;
            }
    }
    return s;
}
static const Rule *find_rule(int kind, int op, char **v, int *score){
    const Rule *r, *best = NULL; int s;
    *score = -1;
    for(r = rules; r; r = r->next){
        if(r->kind != kind || (kind == RU_IF && r->op != op)) continue;
        if((s = rule_score(r, v)) > *score){ *score = s; best = r; }
    }
    return best;
}
/* {{.名前}} は、規則を使うたびに新しくなるその場限りのラベル。seq は使った回の番号 */
static char *expand(const Rule *r, const char *t, char **v, const char *lab, int seq){
    char *o = xstrdup("");
    while(*t){
        const char *b = strstr(t, "{{"), *e = b ? strstr(b, "}}") : NULL;
        const char *val = NULL; char *nm; int i; long long num;
        if(!e){ o = xfmt("%s%s", o, t); break; }
        nm = xsub(b + 2, 0, (int)(e - b - 2));
        for(i = 0; i < r->nopnd; i++) if(r->o[i].kind < RO_NUM && !strcmp(r->o[i].name, nm)){
            val = v[i];                               /* 範囲で選んだ数は、確かめた値そのものを 10 進で書く */
            if(r->o[i].kind == RO_IMM && is_ranged(&r->o[i]) && parse_int(v[i], &num)) val = xfmt("%lld", num);
        }
        if(nm[0] == '.' && nm[1]) val = xfmt("%sr%d_%s", prefix, seq, nm + 1);
        if(r->lab && !strcmp(r->lab, nm)) val = lab;
        if(!val){ src_error(src_line, "ターゲットの規則に '{{%s}}' という名前がありません", nm); val = "?"; }
        o = xfmt("%s%.*s%s", o, (int)(b - t), t, val);
        t = e + 2;
    }
    return o;
}
static void apply(const Rule *r, char **v, char *lab){
    static int rule_seq; const StrList *p; int seq = ++rule_seq;
    for(p = r->out; p; p = p->next){
        char *s = expand(r, p->s, v, lab, seq); size_t n = strlen(s);
        if(r->kind == RU_LABEL) put(1, s, lab);
        else put(0, n && s[n-1] == ':' ? s : xfmt("%s%s", indent, s), NULL);   /* ラベルの行は字下げしない */
    }
    if(lab && r->kind != RU_LABEL) mark(lab);
}
static void emit_label(char *lab){
    int s; const Rule *r = find_rule(RU_LABEL, 0, NULL, &s);
    if(!r){ src_error(src_line, "ターゲットに label の規則がありません"); return; }
    apply(r, NULL, lab);
}
static void emit_goto(char *lab){
    int s; const Rule *r = find_rule(RU_GOTO, 0, NULL, &s);
    if(!r){ src_error(src_line, "ターゲットに goto の規則がありません"); return; }
    apply(r, NULL, lab);
}
static void emit_op(int kind, char *x, char *y, char *z){
    static const char *nm[] = { "label","goto","if","set","add","sub" };
    char *v[3]; int s; const Rule *r;
    v[0] = x; v[1] = y; v[2] = z;
    if(!(r = find_rule(kind, 0, v, &s))){ src_error(src_line, "ターゲットに '%s' の規則がありません", nm[kind]); return; }
    apply(r, v, NULL);
}
static void emit_if(int op, char *a, char *b, char *lab){    /* 左右を入れ替えた規則も探す */
    char *v[2], *w[2]; int s, t; const Rule *r, *q;
    v[0] = a; v[1] = b; w[0] = b; w[1] = a;
    r = find_rule(RU_IF, op, v, &s);
    q = find_rule(RU_IF, op_mirror[op], w, &t);
    if(!r && !q){ src_error(src_line, "ターゲットに 'if %s' の規則がありません", op_names[op]); return; }
    if(t > s) apply(q, w, lab); else apply(r, v, lab);
}

/* ================= 照合 ================= */
typedef struct Cap { char *name, *text; int is_cond; struct Cap *next; } Cap;
typedef struct { const Clause *c; const char *s; int n; int st[32], en[32]; } MatchCtx;

static int match_at(MatchCtx *m, int ei, int si, int ci){
    const Clause *c = m->c; const char *s = m->s; int j = si;
    while(j < m->n && isspace((unsigned char)s[j])) j++;
    if(ei == c->nel) return j == m->n;
    if(c->el[ei].kind == EL_SPACE) {
        /* 語と語の間の空白は省けない（次が文字なら下の prev の判定で見る） */
        return match_at(m, ei + 1, si, ci);
    }
    if(c->el[ei].kind == EL_LIT){
        int prev_lit = ei > 0 && c->el[ei-1].kind == EL_LIT;
        char ch = c->el[ei].ch;
        if(j >= m->n || toupper((unsigned char)s[j]) != toupper((unsigned char)ch)) return 0;
        if(isword(ch) && si > 0 && isword(s[si-1]) && (prev_lit ? j != si : j == si)) return 0;
        return match_at(m, ei + 1, j + 1, ci);
    }
    /* 捕捉: 括弧の釣り合う範囲で、短い方から試す */
    {
        int d = 0, e, q, last = ei + 1 == c->nel;
        if(ci >= 32 || j >= m->n) return 0;
        if(j == si && si > 0 && isword(s[si-1]) && isword(s[j])) return 0;
        for(e = j; e < m->n; e++){
            if(e > j && d == 0 && !last){
                m->st[ci] = j; m->en[ci] = e;
                if(match_at(m, ei + 1, e, ci + 1)) return 1;
            }
            if((q = quoted(s, e))){ e += q - 1; continue; }   /* ')' や '<' は括弧でも演算子でもない */
            if(strchr("([{", s[e])) d++;
            if(strchr(")]}", s[e]) && --d < 0) return 0;
        }
        if(d) return 0;
        m->st[ci] = j; m->en[ci] = m->n;
        return match_at(m, ei + 1, m->n, ci + 1);
    }
}
static Cap *try_clause(const Clause *c, const char *s, int *ok){
    MatchCtx m; Cap *caps = NULL; int i, k = 0;
    m.c = c; m.s = s; m.n = (int)strlen(s);
    if(!(*ok = match_at(&m, 0, 0, 0))) return NULL;
    for(i = 0; i < c->nel; i++) if(c->el[i].kind >= EL_OPERAND){
        Cap *p = xalloc(sizeof *p);
        p->name = c->el[i].name; p->is_cond = c->el[i].kind == EL_COND;
        p->text = xsub(s, m.st[k], m.en[k]); p->next = caps; caps = p; k++;
    }
    return caps;
}
static const Cap *find_cap(const Cap *c, const char *n){ for(; c; c = c->next) if(!strcmp(c->name, n)) return c; return NULL; }

/* ================= 条件 ================= */
enum { N_OPER, N_CMP, N_OR, N_AND, N_NOT };
typedef struct Node { int kind, op; char *a, *b; struct Node *l, *r; } Node;
typedef struct { const char *s; int i; const Cap *env; int bad, depth, after_not; } CondCtx;

static Node *parse_cond(CondCtx *p, int min);
static Node *parse_text(const char *s, const Cap *env);

static const OpDef *op_at(const char *s, int i){      /* s[i] から始まる最長の演算子 */
    const OpDef *best = NULL; size_t bl = 0; int k;
    for(k = 0; k < nops; k++){
        const char *t = ops[k].spell; size_t n = strlen(t), q;
        for(q = 0; q < n && s[i+(int)q] && tolower((unsigned char)s[i+(int)q]) == tolower((unsigned char)t[q]); q++) ;
        if(q < n || n <= bl) continue;
        if(isword(t[0]) && i > 0 && isword(s[i-1])) continue;
        if(isword(t[n-1]) && isword(s[i+(int)n])) continue;
        best = &ops[k]; bl = n;
    }
    return best;
}
static void cond_err(CondCtx *p, const char *msg){
    if(!p->bad) src_error(src_line, "条件 '%s': %s", p->s, msg);
    p->bad = 1;
}
static void skip(CondCtx *p){ while(isspace((unsigned char)p->s[p->i])) p->i++; }
static Node *mknode(int kind, Node *l, Node *r){ Node *n = xalloc(sizeof *n); n->kind = kind; n->l = l; n->r = r; return n; }
static Node *truth(Node *n){                          /* 値だけの条件は「0 でない」 */
    if(n->kind == N_OPER){ n->kind = N_CMP; n->op = OP_NE; n->b = "0"; }
    return n;
}
/* '(' が条件のまとまりなら ')' の位置、違えば -1。中に演算子の無い括弧は、Z80 の (hl) や
 * 68000 の (a0) のようなメモリのオペランドでありうるので残す。`!(x)` の括弧（has = 1）はまとまり。 */
static int group_end(CondCtx *p, int has){
    int d = 0, i, q;
    for(i = p->i; p->s[i]; i++){
        const OpDef *o;
        if((q = quoted(p->s, i))){ i += q - 1; continue; }
        if(p->s[i] == '(') d++;
        else if(p->s[i] == ')' && --d == 0) break;
        else if((o = op_at(p->s, i)) != NULL){ if(o->op != OP_TEXT) has = 1; i += (int)strlen(o->spell) - 1; }
    }
    if(!p->s[i] || !has) return -1;
    { int k = i + 1; const OpDef *o; while(isspace((unsigned char)p->s[k])) k++;
      if(p->s[k] && p->s[k] != ')' && !((o = op_at(p->s, k)) && o->op <= OP_AND)) return -1; }
    return i;
}
static Node *parse_primary(CondCtx *p){
    const OpDef *o; int st, d = 0, has, q; char *t; Node *n; const Cap *c;
    if(++p->depth > 200){ cond_err(p, "括弧が深すぎます"); return mknode(N_OPER, NULL, NULL); }
    skip(p);
    if((o = op_at(p->s, p->i)) && o->op == OP_NOT){
        p->i += (int)strlen(o->spell);
        p->after_not = 1;
        n = mknode(N_NOT, truth(parse_cond(p, o->level)), NULL);
        p->depth--; return n;
    }
    has = p->after_not; p->after_not = 0;
    if(p->s[p->i] == '(' && group_end(p, has) >= 0){
        p->i++; n = truth(parse_cond(p, 0)); skip(p);
        if(p->s[p->i] == ')') p->i++; else cond_err(p, "')' がありません");
        p->depth--; return n;
    }
    for(st = p->i; p->s[p->i]; p->i++){
        char ch = p->s[p->i];
        if((q = quoted(p->s, p->i))){ p->i += q - 1; continue; }
        if(!d && (o = op_at(p->s, p->i))){
            if(o->op == OP_TEXT){ p->i += (int)strlen(o->spell) - 1; continue; }
            if(o->op != OP_NOT) break;
        }
        if(strchr("([{", ch)) d++;
        if(strchr(")]}", ch) && --d < 0) break;
    }
    t = xsub(p->s, st, p->i); p->depth--;
    n = mknode(N_OPER, NULL, NULL); n->a = t;
    if(!*t){ cond_err(p, "オペランドがありません"); return n; }
    if(p->env && (c = find_cap(p->env, t))){
        if(c->is_cond) return truth(parse_text(c->text, NULL));
        n->a = c->text;
    }
    return n;
}
static Node *parse_cond(CondCtx *p, int min){
    Node *l = parse_primary(p), *r; const OpDef *o;
    for(;;){
        skip(p);
        if(p->bad || !(o = op_at(p->s, p->i)) || o->op > OP_AND || o->level < min) return l;
        p->i += (int)strlen(o->spell);
        r = parse_cond(p, o->level + 1);
        if(o->op == OP_OR) l = mknode(N_OR, truth(l), truth(r));
        else if(o->op == OP_AND) l = mknode(N_AND, truth(l), truth(r));
        else {
            if(l->kind != N_OPER || r->kind != N_OPER){ cond_err(p, "比較の左右には値を書きます"); return l; }
            l->kind = N_CMP; l->op = o->op; l->b = r->a;
        }
    }
}
static Node *parse_text(const char *s, const Cap *env){
    CondCtx p; Node *n;
    p.s = s; p.i = 0; p.env = env; p.bad = 0; p.depth = 0; p.after_not = 0;
    n = truth(parse_cond(&p, 0)); skip(&p);
    if(!p.bad && s[p.i]) cond_err(&p, "読めない部分があります");
    if(p.bad){ n = mknode(N_OPER, NULL, NULL); n->a = "0"; truth(n); }
    return n;
}
static int const_cmp(int op, long long a, long long b){
    unsigned long long x = (unsigned long long)a, y = (unsigned long long)b;
    switch(op){
    case OP_EQ: return a == b;  case OP_NE: return a != b;
    case OP_LT: return a < b;   case OP_LE: return a <= b;
    case OP_GT: return a > b;   case OP_GE: return a >= b;
    case OP_LTU: return x < y;  case OP_LEU: return x <= y;
    case OP_GTU: return x > y;  default: return x >= y;
    }
}
static int cond_seq;
static void gen(const Node *n, int sense, char *lab){ /* 条件の真偽が sense なら lab へ。違えば下へ落ちる */
    if(n->kind == N_NOT){ gen(n->l, !sense, lab); return; }
    if(n->kind == N_OR || n->kind == N_AND){
        if((n->kind == N_OR) == sense){ gen(n->l, sense, lab); gen(n->r, sense, lab); }
        else { char *k = xfmt("%sc%d", prefix, ++cond_seq); gen(n->l, !sense, k); gen(n->r, sense, lab); emit_label(k); }
        return;
    }
    { long long a, b; int op = sense ? n->op : op_neg[n->op];
      if(parse_int(n->a, &a) && parse_int(n->b, &b)){ if(const_cmp(op, a, b)) emit_goto(lab); }
      else emit_if(op, n->a, n->b, lab); }
}

/* ================= ブロック ================= */
typedef struct Gen { char *name; int n; struct Gen *next; } Gen;
typedef struct Frame { const Block *b; int id, line, index; Cap *caps; Gen *gens; struct Frame *up; } Frame;
static Frame *top; static int block_seq;

static int has_tag(const Block *b, const char *t){
    const StrList *p;
    if(!strcmp(b->name, t)) return 1;
    for(p = b->tags; p; p = p->next) if(!strcmp(p->s, t)) return 1;
    return 0;
}
/* 複数の行で置かれるラベル（IF の next など）は、置くたびに新しい名前になる */
static char *label_name(Frame *f, const char *name, int place){
    Gen *g; int n;
    if(count_places(f->b, name) < 2) return xfmt("%s%d_%s", prefix, f->id, name);
    for(g = f->gens; g && strcmp(g->name, name); g = g->next) ;
    if(!g){ g = xalloc(sizeof *g); g->name = xstrdup(name); g->next = f->gens; f->gens = g; }
    n = g->n; if(place) g->n++;
    return xfmt("%s%d_%s%d", prefix, f->id, name, n);
}
static char *resolve(const LabelRef *l, const Cap *env){
    Frame *f = top;
    if(l->tag && !strcmp(l->tag, "$")){               /* 捕捉した綴りがそのまま飛び先 */
        const Cap *c = find_cap(env, l->name);
        if(!c) src_error(src_line, "構文の宣言にある '$%s' は捕捉されていません", l->name);
        return c ? c->text : NULL;
    }
    if(l->tag) while(f && !has_tag(f->b, l->tag)) f = f->up;
    if(!f){ src_error(src_line, "ここは '%s' の中ではありません", l->tag ? l->tag : "?"); return NULL; }
    if(!count_places(f->b, l->name)){ src_error(src_line, "ブロック '%s' にラベル '%s' がありません", f->b->name, l->name); return NULL; }
    return label_name(f, l->name, 0);
}
static char *value(const Cap *env, char *n){
    const Cap *c = find_cap(env, n); long long v;
    if(c) return c->text;
    if(!parse_int(n, &v)) src_error(src_line, "構文の宣言にある '%s' は捕捉されていません", n);
    return n;
}
static void run_actions(const Clause *c, const Cap *env){
    const Action *a; char *l;
    for(a = c->act; a; a = a->next) switch(a->kind){
    case ACT_LABEL: emit_label(label_name(top, a->lab.name, 1)); break;
    case ACT_GOTO: if((l = resolve(&a->lab, env))) emit_goto(l); break;
    case ACT_IF: case ACT_UNLESS:
        if((l = resolve(&a->lab, env))) gen(parse_text(a->cond, env), a->kind == ACT_IF, l);
        break;
    case ACT_SET: emit_op(RU_SET, value(env, a->x), value(env, a->y), NULL); break;
    case ACT_ADD: emit_op(RU_ADD, value(env, a->x), value(env, a->y), value(env, a->z)); break;
    case ACT_SUB: emit_op(RU_SUB, value(env, a->x), value(env, a->y), value(env, a->z)); break;
    }
}
static int better(const Clause *a, const Clause *b){  /* 捕捉が少なく、文字の一致が多い方 */
    return !b || a->ncap < b->ncap || (a->ncap == b->ncap && a->nlit > b->nlit);
}
enum { PICK_TOP, PICK_NEW, PICK_OTHER };
static const Clause *pick(const char *s, int which, Cap **caps){
    const Clause *c, *best = NULL; int ok; Cap *k;
    for(c = all_clauses; c; c = c->next){
        int isnew = c->role == ROLE_OPEN || c->role == ROLE_STMT;
        int istop = !isnew && top && c->blk == top->b;
        if(which == PICK_TOP ? !istop : which == PICK_NEW ? !isnew : (isnew || istop)) continue;
        k = try_clause(c, s, &ok);
        if(ok && better(c, best)){ best = c; *caps = k; }
    }
    return best;
}
static void check_scratch(const Cap *c){
    const StrList *p; const char *q;
    for(; c; c = c->next) for(p = scratch; p; p = p->next)
        for(q = c->text; *q; q++)                     /* レジスタ名の大小は区別しない */
            if(!strncasecmp(q, p->s, strlen(p->s)) && (q == c->text || !isword(q[-1])) && !isword(q[strlen(p->s)])){
                src_error(src_line, "'%s' は翻訳器の作業用レジスタなので、構造化構文には書けません", p->s); return; }
}
static int statement(const char *s){                  /* 構造化構文として処理したら 1 */
    Cap *caps = NULL, *p; const Clause *c;
    if((c = pick(s, PICK_TOP, &caps))){
        int same = c->index == top->index && c->role == ROLE_MANY;
        if(c->index <= top->index && !same){ src_error(src_line, "'%s' はここには書けません（%d 行目で始まった %s）", c->text, top->line, top->b->name); return 1; }
        check_scratch(caps);
        if(caps){ for(p = caps; p->next; p = p->next) ; p->next = top->caps; top->caps = caps; }
        top->index = c->index;
        run_actions(c, top->caps);
        if(c->role == ROLE_CLOSE) top = top->up;
        return 1;
    }
    if((c = pick(s, PICK_NEW, &caps))){
        check_scratch(caps);
        if(c->role == ROLE_OPEN){
            Frame *f = xalloc(sizeof *f);
            f->b = c->blk; f->id = ++block_seq; f->line = src_line; f->caps = caps; f->up = top; top = f;
        }
        run_actions(c, caps);
        return 1;
    }
    if((c = pick(s, PICK_OTHER, &caps))){
        if(top) src_error(src_line, "'%s' は %d 行目で始まった %s と合いません", c->text, top->line, top->b->name);
        else src_error(src_line, "'%s' に合う %s の始まりがありません", c->text, c->blk->name);
        return 1;
    }
    return 0;
}

/* ================= ソース ================= */
static int comment_pos(const char *s){
    int i, q = 0; size_t n = strlen(comments[0]);
    for(i = 0; s[i]; i++){
        if(q){ if(s[i] == '\\' && s[i+1]) i++; else if(s[i] == q) q = 0; continue; }
        if(s[i] == '"'){ q = '"'; continue; }
        if(s[i] == '\'' && s[i+1] && (s[i+2] == '\'' || (s[i+1] == '\\' && s[i+2] && s[i+3] == '\''))){ i += s[i+2] == '\'' ? 2 : 3; continue; }
        if(!strncmp(s + i, comments[0], n)) return i;
    }
    return i;
}
static void source_line(char *s, int listing){
    int n, i = 0, k, first; char *code, *cm; char *body;
    n = (int)strlen(s); while(n && (s[n-1] == '\n' || s[n-1] == '\r')) s[--n] = 0;
    k = comment_pos(s);
    cm = s[k] ? xstrdup(s + k + strlen(comments[0])) : NULL;
    code = xalloc((unsigned long)k + 1); memcpy(code, s, (size_t)k);
    while(code[i] == ' ' || code[i] == '\t') i++;
    indent = i ? xalloc((unsigned long)i + 1) : "\t";
    if(i) memcpy(indent, code, (size_t)i);
    body = xsub(code, i, k);
    first = nout;
    if(*body){
        int done = statement(body);
        if(!done){                                    /* 「ラベル: 構造化構文」 */
            int j = 0; while(isword(body[j]) || body[j] == '.') j++;
            if(j && body[j] == ':' && isspace((unsigned char)body[j+1])){
                char *l = xsub(body, 0, j + 1);
                put(0, l, NULL);
                if(statement(body + j + 1 + (int)strspn(body + j + 1, " \t"))) done = 1; else nout--;
            }
        }
        if(done){
            if(listing || cm){
                char *t = listing ? xfmt("%s%s %d: %s%s%s", indent, comments[1], src_line, body, cm ? "  " : "", cm ? cm : "")
                                  : xfmt("%s%s%s", indent, comments[1], cm);
                put(0, t, NULL);                      /* 注釈は出した命令の前に置く */
                { OutItem t2 = out[nout-1]; memmove(out + first + 1, out + first, (size_t)(nout - 1 - first) * sizeof *out); out[first] = t2; }
            }
            return;
        }
    }
    if(cm) put(0, xfmt("%s%s%s", code, comments[1], cm), NULL);
    else put(0, xstrdup(s), NULL);
}

int main(int argc, char **argv){
    const char *files[3], *ofile = NULL; int nf = 0, i, listing = 0; FILE *f, *o = stdout;
    char *line = NULL; size_t cap = 0;
    for(i = 1; i < argc; i++){
        if(!strcmp(argv[i], "-l")) listing = 1;
        else if(!strcmp(argv[i], "-o") && i + 1 < argc) ofile = argv[++i];
        else if(nf < 3 && argv[i][0] != '-') files[nf++] = argv[i];
        else { nf = 0; break; }
    }
    if(nf != 3){ fputs("使い方: saxx [-l] [-o 出力] 構文.syn ターゲット.tgt ソース\n", stderr); return 2; }
    if(decl_parse(files[0])) return 1;
    if(cur_block){ decl_error(cur_block->line, ".block %s が閉じていません", cur_block->name); return 1; }
    reading_target = 1;
    if(decl_parse(files[1])) return 1;

    src_file = files[2];
    if(!(f = fopen(src_file, "r"))){ fprintf(stderr, "saxx: %s を開けません\n", src_file); return 1; }
    while(getline(&line, &cap, f) >= 0){ src_line++; source_line(line, listing); }
    fclose(f);
    for(; top; top = top->up) src_error(top->line, "ここで始まった %s が閉じていません", top->b->name);
    if(src_errors){ fprintf(stderr, "saxx: 誤りが %d 個あるので、何も出力しません\n", src_errors); return 1; }
    if(ofile && !(o = fopen(ofile, "w"))){ fprintf(stderr, "saxx: %s に書けません\n", ofile); return 1; }
    for(i = 0; i < nout; i++) if(!out[i].is_label || is_used(out[i].name)){ fputs(out[i].text, o); fputc('\n', o); }
    if(fflush(o) || (ofile && fclose(o))){ fputs("saxx: 書き込みに失敗しました\n", stderr); return 1; }
    return 0;
}
