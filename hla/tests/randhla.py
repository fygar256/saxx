#!/usr/bin/env python3
"""ランダムな HLA の条件式を、符号・大きさ・メモリの番地の形を混ぜて作り、Python の計算と実行結果を比べる。
   使い方: AXX=<axx のディレクトリ> randhla.py [種] [個数]"""
import os, random, subprocess, sys, tempfile
R = random.Random(int(sys.argv[1]) if len(sys.argv) > 1 else 1); N = int(sys.argv[2]) if len(sys.argv) > 2 else 200
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
V = {4: [0, 1, 2, -1, -2, 5, 100, -100, 2**31-1, -2**31], 1: [0, 1, 2, -1, 5, 100, -100, 127, -128]}
u = lambda v, z: v & (1 << 8*z) - 1
OPS = {'=': lambda a, b: a == b, '==': lambda a, b: a == b, '<>': lambda a, b: a != b, '!=': lambda a, b: a != b,
       '<': lambda a, b: a < b, '<=': lambda a, b: a <= b, '>': lambda a, b: a > b, '>=': lambda a, b: a >= b}
src = ['program r;', '#include( "stdlib.hhf" );', 'static', ' vsi: int32; vsu: uns32; vbi: int8; vbu: uns8; arr: int32[8];', 'var vli: int32; vlu: uns32;', 'begin r;']; want = ''
for i in range(N):
    st = {k: R.choice(V[4]) for k in ('eax', 'edx', 'vsi', 'vsu', 'vli', 'vlu', 'ar')}; st.update({k: R.choice(V[1]) for k in ('bl', 'vbi', 'vbu')})
    ix = R.randrange(8)
    for k, v in st.items():
        if k != 'ar': src.append(f' mov( {v}, {k} );')
    src += [f' mov( {ix}, ecx );', f' mov( {st["ar"]}, arr[ ecx*4 ] );', f' lea( edi, arr[ {4*ix} ] );']
    # 綴り: (値, 大きさ, 符号付きか, メモリか)
    A = {'eax': ('eax', 4, 0, 0), 'edx': ('edx', 4, 0, 0), '(type int32 eax)': ('eax', 4, 1, 0), 'vsi': ('vsi', 4, 1, 1), 'vsu': ('vsu', 4, 0, 1), 'vli': ('vli', 4, 1, 1), 'vlu': ('vlu', 4, 0, 1),
         'arr[ ecx*4 ]': ('ar', 4, 1, 1), '(type uns32 [edi])': ('ar', 4, 0, 1), f'arr[ ecx*4 + 4 - 4 ]': ('ar', 4, 1, 1), 'bl': ('bl', 1, 0, 0), '(type int8 bl)': ('bl', 1, 1, 0), 'vbi': ('vbi', 1, 1, 1), 'vbu': ('vbu', 1, 0, 1)}
    mem = [0]
    def term():
        while True:
            a = R.choice(list(A)); n, z, sg, m = A[a]
            if mem[0] + m <= 3: break
        mem[0] += m; k = R.random()
        if k < .15: return a, u(st[n], z) != 0
        if k < .3:
            lo, hi = sorted(R.sample([0, 1, 2, 5, 50, 100, 120], 2)); x = st[n] if sg else u(st[n], z); neg = R.random() < .5
            return f"{a} {'not ' * neg}in {lo}..{hi}", (lo <= x <= hi) != neg
        o = R.choice(list(OPS))
        c = [b for b in A if A[b][1] == z and not (m and A[b][3]) and mem[0] + A[b][3] <= 4]
        if R.random() < .4 or not c:
            v = R.choice(V[z]); return f'{a} {o} {v}', OPS[o](st[n], v) if sg else OPS[o](u(st[n], z), u(v, z))
        b = R.choice(c); q = A[b]; mem[0] += q[3]
        return f'{a} {o} {b}', OPS[o](st[n], st[q[0]]) if sg or q[2] else OPS[o](u(st[n], z), u(st[q[0]], z))
    def cond(d):
        if d == 0 or mem[0] >= 3 or R.random() < .3: return term()
        a, x = cond(d-1); k = R.random()
        if k < .3: return f'!( {a} )', not x
        if mem[0] >= 3: return a, x
        b, y = cond(d-1)
        return (f'( {a} ) && ( {b} )', x and y) if k < .65 else (f'( {a} ) || ( {b} )', x or y)
    c, w = cond(R.randint(0, 3)); f = i % 3
    if f == 0: src.append(f' if( {c} ) then stdout.put( "1" ); else stdout.put( "0" ); endif;')
    elif f == 1: src.append(f' if( false ) then elseif( {c} ) then stdout.put( "1" ); else stdout.put( "0" ); endif;')
    else: src.append(f' while( {c} ) do stdout.put( "1" ); jmp w{i}; endwhile; stdout.put( "0" ); w{i}:')
    src.append(f' // {c}'); want += str(int(bool(w)))
src.append('end r;')
with tempfile.TemporaryDirectory() as d:
    open(d+'/r.hla', 'w').write('\n'.join(src) + '\n')
    subprocess.run([H+'/hlasx', d+'/r.hla', d+'/r'], check=True)
    got = subprocess.run([d+'/r'], stdout=subprocess.PIPE).stdout.decode()
cs = [l for l in src if l.startswith(' // ')]; bad = [i for i in range(N) if i >= len(got) or got[i] != want[i]]
for i in bad[:6]: print('不一致', cs[i], '期待', want[i])
print(f'HLA 条件 種{sys.argv[1] if len(sys.argv) > 1 else 1}: {N-len(bad)}/{N} 一致'); sys.exit(bool(bad) or len(got) != N)
