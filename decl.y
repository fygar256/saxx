%{
/* decl.y -- 構文ファイルとターゲットファイルの文法（yacc） */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "saxx.h"
int yylex(void);
static void yyerror(const char *s){ decl_error(decl_line, "%s", s); }
static Action *mk(int kind){ Action *a = xalloc(sizeof *a); a->kind = kind; return a; }
static Action *chain(Action *l, Action *a){
    Action *p = l;
    if(!l) return a;
    while(p->next) p = p->next;
    p->next = a;
    return l;
}
static RuleOpnd ropnd(int kind, char *s){
    RuleOpnd o; o.kind = kind; o.name = s; o.num = kind == RO_NUM ? strtoll(s, NULL, 0) : 0;
    o.lo = LLONG_MIN; o.hi = LLONG_MAX;
    return o;
}
%}
%union { char *str; int num; Action *act; LabelRef lab; StrList *list; RuleOpnd ro; }
%define parse.error verbose
%token NL SEP GOTO UNLESS A_IF ASSIGN
%token K_COMMENT K_OP K_BLOCK K_ENDBLOCK K_PREFIX K_SCRATCH K_LABEL K_IF
%token K_TYPE K_ACCESS K_WIDTH K_IMM
%token K_TEMP K_SAVED K_ARGS K_STACKARGS K_RESULT K_FRAME K_WORD K_ALIGN K_REG K_CALL
%token <num> ROLE K_ONE K_SET K_ARITH
%token <str> ID NUM STR PATTERN CONDGOTO
%type <act> actions action
%type <lab> lref
%type <list> ids strs nums quals
%type <str> opnd
%type <ro> ro
%%
file : %empty | file line ;
line : NL
     | directive NL
     | ROLE PATTERN actions NL      { add_clause($1, $2, $3, decl_line - 1); }
     | rule NL
     | error NL                     { yyerrok; }
     ;
directive
     : K_COMMENT STR                { set_comment($2); }
     | K_OP NUM ID STR              { add_op(atoi($2), $3, $4); }
     | K_BLOCK ID ids               { begin_block($2, $3); }
     | K_ENDBLOCK                   { end_block(); }
     | K_PREFIX STR                 { set_prefix($2); }
     | K_SCRATCH ids                { set_scratch($2); }
     | K_TEMP ids                   { set_temp($2); }
     | K_SAVED ids                  { set_saved($2); }
     | K_ARGS ids                   { set_args($2); }
     | K_STACKARGS NUM NUM ID       { set_stackargs($2, $3, $4, NULL); }
     | K_STACKARGS NUM NUM ID ID    { set_stackargs($2, $3, $4, $5); }
     | K_RESULT ID                  { set_result($2); }
     | K_FRAME ID NUM               { set_frame($2, $3); }
     | K_WORD NUM                   { set_word($2); }
     | K_ALIGN NUM                  { set_align($2); }
     | K_TYPE ID NUM ID             { add_type($2, $3, $4); }
     | K_ACCESS NUM ':' ids         { add_access($2, $4); }
     | K_WIDTH nums                 { set_width($2); }
     | K_IMM NUM NUM                { set_imm($2, $3); }
     | K_REG ids                    { add_reg($2, NULL); }
     | K_REG ids ':' ids            { add_reg($2, $4); }
     ;
ids  : %empty                       { $$ = NULL; }
     | ids ID                       { $$ = str_append($1, $2); }
     ;
nums : %empty                       { $$ = NULL; }
     | nums NUM                     { $$ = str_append($1, $2); }
     ;
quals: %empty                       { $$ = NULL; }                     /* load.s8.u8 のような型の並び */
     | quals '.' ID                 { $$ = str_append($1, $3); }
     ;
actions
     : %empty                       { $$ = NULL; }
     | action                       { $$ = $1; }
     | actions ';' action           { $$ = chain($1, $3); }
     ;
action
     : ID ':'                       { $$ = mk(ACT_LABEL); $$->lab.name = $1; }
     | ID ids                       { $$ = named_action($1, $2); }     /* enter f p など */
     | GOTO lref                    { $$ = mk(ACT_GOTO); $$->lab = $2; }
     | A_IF CONDGOTO lref           { $$ = mk(ACT_IF); $$->cond = $2; $$->lab = $3; }
     | UNLESS CONDGOTO lref         { $$ = mk(ACT_UNLESS); $$->cond = $2; $$->lab = $3; }
     | ID ASSIGN opnd               { $$ = mk(ACT_SET); $$->x = $1; $$->y = $3; }
     | ID ASSIGN opnd '+' opnd      { $$ = mk(ACT_ADD); $$->x = $1; $$->y = $3; $$->z = $5; }
     | ID ASSIGN opnd '-' opnd      { $$ = mk(ACT_SUB); $$->x = $1; $$->y = $3; $$->z = $5; }
     ;
lref : ID                           { $$.tag = NULL; $$.name = $1; }
     | ID '.' ID                    { $$.tag = $1; $$.name = $3; }
     | '$' ID                       { $$.tag = "$"; $$.name = $2; }
     ;
opnd : ID | NUM ;
rule : K_LABEL ID SEP strs          { add_rule(RU_LABEL, NULL, 0, NULL, $2, $4); }
     | GOTO ID SEP strs             { add_rule(RU_GOTO, NULL, 0, NULL, $2, $4); }
     | K_CALL ID SEP strs           { add_rule(RU_CALL, NULL, 0, NULL, $2, $4); }
     | K_ONE quals ro SEP strs      { RuleOpnd o[1]; o[0] = $3; add_rule($1, NULL, 1, o, NULL, $5); rule_types($2); }
     | K_IF ID ro ',' ro GOTO ID SEP strs
                                    { RuleOpnd o[2]; o[0] = $3; o[1] = $5; add_rule(RU_IF, $2, 2, o, $7, $9); }
     | K_SET quals ro ',' ro SEP strs
                                    { RuleOpnd o[2]; o[0] = $3; o[1] = $5; add_rule($1, NULL, 2, o, NULL, $7); rule_types($2); }
     | K_ARITH ro ',' ro ',' ro SEP strs
                                    { RuleOpnd o[3]; o[0] = $2; o[1] = $4; o[2] = $6; add_rule($1, NULL, 3, o, NULL, $8); }
     ;
strs : STR                          { $$ = str_append(NULL, $1); }
     | strs STR                     { $$ = str_append($1, $2); }
     ;
ro   : ID                           { $$ = ropnd(RO_VAR, $1); }
     | '#' ID                       { $$ = ropnd(RO_IMM, $2); }
     | '#' ID '[' NUM ':' NUM ']'   { $$ = ropnd(RO_IMM, $2); $$.lo = strtoll($4, NULL, 0); $$.hi = strtoll($6, NULL, 0);
                                      if($$.lo > $$.hi) decl_error(decl_line, "範囲 [%s:%s] の下限が上限より大きいです", $4, $6); }
     | NUM                          { $$ = ropnd(RO_NUM, $1); }
     | STR                          { $$ = ropnd(RO_TEXT, $1); }
     ;
%%
