%{
/* decl.l -- 構文ファイルとターゲットファイルの字句解析（lex） */
#include <string.h>
#include <stdlib.h>
#include "saxx.h"
#include "decl.tab.h"

static char *buf; static size_t blen, bcap;
static void b0(void){ blen = 0; if(!buf){ bcap = 64; buf = xalloc(bcap); } buf[0] = 0; }
static void bc(char c){
    if(blen + 2 > bcap){ bcap *= 2; buf = realloc(buf, bcap); }
    buf[blen++] = c; buf[blen] = 0;
}
static char *btrim(void){
    char *s = buf;
    while(*s == ' ' || *s == '\t') s++;
    while(blen && (buf[blen-1] == ' ' || buf[blen-1] == '\t') && buf + blen > s) buf[--blen] = 0;
    return xstrdup(s);
}
static int strret;
%}
%option noyywrap nounput noinput
%x ARG PAT ACT COND STRING CMNT
ID   [A-Za-z_][A-Za-z0-9_]*
NUM  -?(0[xX][0-9A-Fa-f]+|[0-9]+)
WS   [ \t\r]
%%
<INITIAL>^{WS}*"//"[^\n]*     ;
<INITIAL,ARG,ACT>"/*"         { strret = YY_START; BEGIN(CMNT); }
<CMNT>"*/"                    BEGIN(strret);
<CMNT>\n                      decl_line++;
<CMNT>.                       ;
<INITIAL,ARG,ACT,COND>\\\r?\n decl_line++;
<INITIAL,ARG,ACT>{WS}+        ;

<INITIAL>".comment"           { BEGIN(ARG); return K_COMMENT; }
<INITIAL>".op"                { BEGIN(ARG); return K_OP; }
<INITIAL>".block"             { BEGIN(ARG); return K_BLOCK; }
<INITIAL>".endblock"          { BEGIN(ARG); return K_ENDBLOCK; }
<INITIAL>".prefix"            { BEGIN(ARG); return K_PREFIX; }
<INITIAL>".scratch"           { BEGIN(ARG); return K_SCRATCH; }
<INITIAL>".temp"              { BEGIN(ARG); return K_TEMP; }
<INITIAL>".saved"             { BEGIN(ARG); return K_SAVED; }
<INITIAL>".args"              { BEGIN(ARG); return K_ARGS; }
<INITIAL>".stackargs"         { BEGIN(ARG); return K_STACKARGS; }
<INITIAL>".result"            { BEGIN(ARG); return K_RESULT; }
<INITIAL>".frame"             { BEGIN(ARG); return K_FRAME; }
<INITIAL>".word"              { BEGIN(ARG); return K_WORD; }
<INITIAL>".align"             { BEGIN(ARG); return K_ALIGN; }
<INITIAL>".type"              { BEGIN(ARG); return K_TYPE; }
<INITIAL>".access"            { BEGIN(ARG); return K_ACCESS; }
<INITIAL>".width"             { BEGIN(ARG); return K_WIDTH; }
<INITIAL>".imm"               { BEGIN(ARG); return K_IMM; }
<INITIAL>".reg"               { BEGIN(ARG); return K_REG; }
<INITIAL>"open"               { yylval.num = ROLE_OPEN;  b0(); BEGIN(PAT); return ROLE; }
<INITIAL>"many"               { yylval.num = ROLE_MANY;  b0(); BEGIN(PAT); return ROLE; }
<INITIAL>"opt"                { yylval.num = ROLE_OPT;   b0(); BEGIN(PAT); return ROLE; }
<INITIAL>"close"              { yylval.num = ROLE_CLOSE; b0(); BEGIN(PAT); return ROLE; }
<INITIAL>"stmt"               { yylval.num = ROLE_STMT;  b0(); BEGIN(PAT); return ROLE; }
<INITIAL>"label"              { BEGIN(ARG); return K_LABEL; }
<INITIAL>"goto"               { BEGIN(ARG); return GOTO; }
<INITIAL>"call"               { BEGIN(ARG); return K_CALL; }
<INITIAL>"enter"              { yylval.num = RU_ENTER; BEGIN(ARG); return K_ONE; }
<INITIAL>"leave"              { yylval.num = RU_LEAVE; BEGIN(ARG); return K_ONE; }
<INITIAL>"args"               { yylval.num = RU_ARGS;  BEGIN(ARG); return K_ONE; }
<INITIAL>"unargs"             { yylval.num = RU_UNARGS; BEGIN(ARG); return K_ONE; }
<INITIAL>"arg"                { yylval.num = RU_ARG;   BEGIN(ARG); return K_SET; }
<INITIAL>"ref"                { yylval.num = RU_REF;   BEGIN(ARG); return K_ONE; }
<INITIAL>"var"                { yylval.num = RU_VAR;   BEGIN(ARG); return K_ONE; }
<INITIAL>"load"               { yylval.num = RU_LOAD;  BEGIN(ARG); return K_SET; }
<INITIAL>"store"              { yylval.num = RU_STORE; BEGIN(ARG); return K_SET; }
<INITIAL>"addr"               { yylval.num = RU_ADDR;  BEGIN(ARG); return K_SET; }
<INITIAL>"if"                 { BEGIN(ARG); return K_IF; }
<INITIAL>"set"                { yylval.num = RU_SET; BEGIN(ARG); return K_SET; }
<INITIAL>"add"                { yylval.num = RU_ADD; BEGIN(ARG); return K_ARITH; }
<INITIAL>"sub"                { yylval.num = RU_SUB; BEGIN(ARG); return K_ARITH; }

<PAT>"::"                     { yylval.str = btrim(); BEGIN(ACT); return PATTERN; }
<PAT>\\:                      { bc('\\'); bc(':'); }
<PAT>\n                       { decl_error(decl_line, "'::' がありません"); decl_line++; BEGIN(INITIAL); return NL; }
<PAT>.                        bc(yytext[0]);

<ACT>"unless"                 { b0(); BEGIN(COND); return UNLESS; }
<ACT>"if"                     { b0(); BEGIN(COND); return A_IF; }
<COND>{WS}+"goto"/{WS}        { yylval.str = btrim(); BEGIN(ACT); return CONDGOTO; }
<COND>\n                      { decl_error(decl_line, "条件の後ろに goto がありません"); decl_line++; BEGIN(INITIAL); return NL; }
<COND>.                       bc(yytext[0]);
<ARG,ACT>"goto"               return GOTO;
<ACT>":="                     return ASSIGN;
<INITIAL,ARG>"::"             return SEP;

<INITIAL,ARG,ACT>{ID}         { yylval.str = xstrdup(yytext); return ID; }
<INITIAL,ARG,ACT>{NUM}        { yylval.str = xstrdup(yytext); return NUM; }
<INITIAL,ARG,ACT>\"           { b0(); strret = YY_START; BEGIN(STRING); }
<STRING>\"                    { yylval.str = xstrdup(buf); BEGIN(strret); return STR; }
<STRING>\\t                   bc('\t');
<STRING>\\[\"\\]              bc(yytext[1]);
<STRING>\n                    { decl_error(decl_line, "文字列が閉じていません"); decl_line++; BEGIN(INITIAL); return NL; }
<STRING>.                     bc(yytext[0]);
<INITIAL,ARG,ACT>\n           { decl_line++; BEGIN(INITIAL); return NL; }
<INITIAL,ARG,ACT>.            return yytext[0];
%%
int decl_parse(const char *path){
    FILE *f = fopen(path, "r");
    if(!f){ fprintf(stderr, "saxx: %s を開けません\n", path); return 1; }
    decl_file = path; decl_line = 1;
    yyrestart(f); BEGIN(INITIAL);
    yyparse();
    fclose(f);
    return decl_errors != 0;
}
