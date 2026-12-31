#!/usr/bin/env python3
"""C コンパイラの作った関数と互いに呼び合い、レジスタとスタックで渡す引数 12 個が ABI どおりかを確かめる。
   使い方: abi.py <axx のディレクトリ> <x86|rv|rvfar|a64>（x86 以外はクロスの gcc と qemu が要る）"""
import os, subprocess, sys, tempfile
AXX, CPU = sys.argv[1], sys.argv[2]
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
tgt, pat, cc, run, H, T = {
    'x86': ('x86_64', 'x86_64', 'gcc', [], 'rax', 'rcx'),
    'rv': ('riscv64', 'riscv64full', 'riscv64-linux-gnu-gcc', ['qemu-riscv64-static'], 't0', 't1'),
    'rvfar': ('riscv64_far', 'riscv64full', 'riscv64-linux-gnu-gcc', ['qemu-riscv64-static'], 't0', 't1'),
    'a64': ('aarch64', 'aarch64', 'aarch64-linux-gnu-gcc', ['qemu-aarch64-static'], 'x9', 'x10')}[CPU]
C = '''#include <stdint.h>
typedef int64_t L;
#define P L a,L b,L c,L d,L e,L f,L g,L h,int8_t i,uint16_t j,int32_t k,L l
L cf(P){ return a+2*b+3*c+4*d+5*e+6*f+7*g+8*h+9*i+10*(L)j+11*(L)k+12*l; }
L sf(P); L viac(L a,L b);
int main(void){
  for(L n=0;n<200;n++){ int8_t i=(int8_t)(n*7); uint16_t j=(uint16_t)(n*977); int32_t k=(int32_t)(n*-99991);
    if(sf(n,1,-2,3,n,5,6,7,i,j,k,n<<20)!=cf(n,1,-2,3,n,5,6,7,i,j,k,n<<20)) return 1;
    if(viac(n,-n)!=cf(n,-n,1,2,3,4,5,6,-7,60000,-70000,n)) return 2; }
  return 0; }
'''
def source(big):                                           # big: スタックの引数に直接届かない大きさのフレーム
    ty = {'i': ': s8', 'j': ': u16', 'k': ': s32'}
    o = ['.extern cf', '.global sf', '.global viac', '.section .text',
         'proc sf(' + ', '.join('p' + q + ty.get(q, '') for q in 'abcdefghijkl') + ')',
         '\tlocal s, n' + (', big[6000]' if big else ''), '\tlet s = 0']
    for m, q in enumerate('abcdefghijkl', 1):
        o += [f'\tfor n = 1 to {m}', f'\tlet {H} = s', f'\tlet {T} = p{q}',
              f'\tadd {H}, {T}' if CPU == 'x86' else f'\tadd {H}, {H}, {T}', f'\tlet s = {H}', '\tnext']
    return '\n'.join(o + ['\treturn s', 'endp', 'proc viac(a, b)', '\tlocal r',
        '\tcall cf(a, b, 1, 2, 3, 4, 5, 6, -7, 60000, -70000, a) -> r', '\treturn r', 'endp', '.endsection']) + '\n'
ng = 0
for big in (0, 1):
    with tempfile.TemporaryDirectory() as d:
        p = lambda n: os.path.join(d, n)
        open(p('c.c'), 'w').write(C); open(p('t.sx'), 'w').write(source(big))
        subprocess.run([HERE + '/saxx', HERE + '/syntax/struct.syn', f'{HERE}/target/{tgt}.tgt', p('t.sx'), '-o', p('t.s')], check=True)
        subprocess.run([AXX + '/caxx', f'{AXX}/patfile/{pat}.axx', p('t.s'), '-o', p('t.o')], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if CPU in ('rv', 'rvfar'):                         # gcc の既定（lp64d）と結べるよう e_flags をそろえる。整数だけなので呼び出しの形は同じ
            with open(p('t.o'), 'r+b') as f: f.seek(0x30); f.write(b'\x04')
        subprocess.run([cc, '-O2', '-static', '-no-pie', '-z', 'noexecstack', p('c.c'), p('t.o'), '-o', p('t')], check=True)
        r = subprocess.run(run + [p('t')]).returncode
        print(f'{"OK" if r == 0 else "NG"} C との呼び合い {CPU}{"（大きいフレーム）" if big else ""}' + (f' -> {r}' if r else '')); ng |= r != 0
sys.exit(ng)
