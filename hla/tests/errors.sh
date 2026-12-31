#!/bin/sh
# 誤りのあるソースを、黙って通さず誤りにするか
D=$(cd "$(dirname "$0")/.." && pwd); T=$(mktemp); trap 'rm -f "$T"' EXIT; ng=0; n=0
t(){ n=$((n+1)); printf 'program t;\n%s\nbegin t;\n%s\nend t;\n' "$1" "$2" > "$T"; if python3 "$D/hla2sx.py" "$T" >/dev/null 2>"$T.e"; then echo "NG 通ってしまった: $1 $2"; ng=1; elif grep -q Traceback "$T.e"; then echo "NG 例外: $2"; tail -1 "$T.e"; ng=1; fi; rm -f "$T.e"; }
t '' 'mov( eax, bl );'; t '' 'mov( 0, [eax] );'; t '' 'mov( eax, 5 );'; t '' 'foo( 1 );'; t '' 'mov( 300, al );'
t '' 'if( eax = 1 ) then'; t '' 'endif;'; t '' 'else'; t '' 'break;'; t '' 'jmp nowhere;'; t '' 'exit other;'
t '' 'if( 5 < eax ) then endif;'; t 'static a:dword; b:dword;' 'if( a = b ) then endif;'; t 'static a:dword; b:dword;' 'add( a, b );'
t 'procedure p( x: dword ); begin p; end p;' 'p();'; t 'procedure p( x: dword ); begin p; end p;' 'p( al );'
t 'procedure p( var x: dword ); begin p; end p;' 'p( 5 );'; t 'procedure p; @forward;' 'p();'; t 'static a: real32;' ''; t 'static a: dword; a: byte;' ''
t 'static eax: dword;' ''; t 'procedure p( ch: byte ); begin p; end p;' ''; t 'static a: byte := 256;' ''; t 'static a: byte[3] := [1,2];' ''
t '' 'try endtry;'; t '' 'mov( "abc, eax );'; t '' 'mov( 1, eax )'; t '#include( "my.hhf" )' ''; t '' 'if( eax in 5..1 ) then endif;'; t '' 'if( @q ) then endif;'
t 'procedure p; var v: dword; procedure q; begin q; mov( v, eax ); end q; begin p; end p;' ''; t '' 'stdout.put( eax:5 );'; t '' 'a: a: nop();' ; t '' 'mov( eax );'; t '' 'mov( , eax );'
[ $ng = 0 ] && echo "OK 誤りの検出 $n 件"; exit $ng
