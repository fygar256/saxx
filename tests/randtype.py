#!/usr/bin/env python3
"""型を付けた引数・変数・戻り値で、代入・比較・FOR の結果を Python の計算と比べる。
   使い方: randtype.py <axx のディレクトリ> <x86|rv|rvfar|a64> [種] [個数]"""
import random, subprocess, sys, os, tempfile
AXX, CPU = sys.argv[1], sys.argv[2]
seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
N = int(sys.argv[4]) if len(sys.argv) > 4 else 200
R = random.Random(seed); M = (1 << 64) - 1
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
F = 'rv' if CPU == 'rvfar' else CPU
AR = {'x86': 'rdi rsi rdx rcx r8 r9', 'rv': 'a0 a1 a2 a3 a4 a5 a6 a7', 'a64': 'x0 x1 x2 x3 x4 x5 x6 x7'}[F].split()
SV = {'x86': 'rbx', 'rv': 's1', 'a64': 'x19'}[F]           # 呼ばれた側が保存するレジスタ
H = {'x86': 'rax', 'rv': 't0', 'a64': 'x9'}[F]; T = {'x86': 'rcx', 'rv': 't1', 'a64': 'x10'}[F]
TY = {f'{s}{n}': (n, s == 'u') for s in 'su' for n in (8, 16, 32, 64)}
CMP = {'==': lambda a, b: a == b, '!=': lambda a, b: a != b, '<': lambda a, b: a < b, '<=': lambda a, b: a <= b, '>': lambda a, b: a > b, '>=': lambda a, b: a >= b}
def wrap(t, v):                                            # 型 t の変数に入れたときの値
    n, u = TY[t]; v &= (1 << n) - 1
    return v if u or v < 1 << n - 1 else v - (1 << n)
def rng(t): n, u = TY[t]; return (0, (1 << n) - 1) if u else (-(1 << n - 1), (1 << n - 1) - 1)
def const(t):
    lo, hi = rng(t); return min(hi, max(lo, R.choice([lo, lo + 1, hi, hi - 1, 0, 1, -1, 100, 200, 5000, 70000, 1 << 31, (1 << 32) - 1])))
def spell(v): return hex(v) if v >= 0 and R.random() < .3 else str(v)
def pick(): return R.choice(list(TY))
def add(a, b): return f'\tadd {a}, {b}' if F == 'x86' else f'\tadd {a}, {a}, {b}'
def ld(r, v): return {'x86': f'\tmov {r}, {v}', 'rv': f'\tld {r}, {v}', 'a64': f'\tldr {r}, {v}'}[F]
def mv(a, b): return f'\t{"mv" if F == "rv" else "mov"} {a}, {b}'
def li(r, n):
    if F != 'a64': return [f'\t{"li" if F == "rv" else "mov"} {r}, {n}']
    return [f'\tmovz {r}, #{n & 0xffff}'] + [f'\tmovk {r}, #{n >> k & 0xffff}, lsl #{k}' for k in (16, 32, 48)]
body, main, want = [], ['.export _start', '.section .text', '_start:'], []
for i in range(N):
    np = R.randint(0, len(AR)); pt = [pick() for _ in range(np)]; rt = pick()
    # 引数には、型に入らない値もレジスタで渡す。受け取った側が型の大きさに切る
    raw = [const(R.choice([pt[j], pt[j], pick()])) for j in range(np)]; args = []
    late = R.random() < .5 and np > 0
    for j in range(np):
        if j == 0 and late: main += li(H, wrap('s64', raw[0])); args.append(H)
        else: raw[j] = wrap(pt[j], raw[j]); args.append(spell(raw[j]))
    T1 = {f'p{j}': pt[j] for j in range(np)}; V = {f'p{j}': wrap(pt[j], raw[j]) for j in range(np)}
    dec = []
    for j in range(R.randint(2, 7)):                       # 大きさの違う変数を混ぜて並べ、隣を壊さないかも見る
        t = pick(); T1[f'v{j}'] = t
        dec.append(f'v{j}: {t}')
        if R.random() < .3: dec.append(f'b{j}[{R.randint(1, 9)}]: {pick()}')
    main.append(f'\tcall case{i}({", ".join(args)}) -> {SV}')
    B = [f'proc case{i}({", ".join(f"p{j}: {pt[j]}" for j in range(np))}): {rt}', f'\tuses {SV}', f'\tlocal {", ".join(dec)}', '\tlocal acc, z: u8']
    for j in [d.split(':')[0] for d in dec if d[0] == 'v']: c = const(T1[j]); B.append(f'\tlet {j} = {spell(c)}'); V[j] = c
    for _ in range(R.randint(2, 8)):                       # 型の違う変数の間の代入、レジスタを経た代入
        a, b = R.choice(list(V)), R.choice(list(V))
        if R.random() < .5: B.append(f'\tlet {a} = {b}')
        else: B += [f'\tlet {H} = {b}', f'\tlet {a} = {H}']
        V[a] = wrap(T1[a], V[b])
    acc = 0; B.append('\tlet acc = 0')
    for q in range(3):                                     # 比較
        while True:
            a = R.choice(list(V)); o = R.choice(list(CMP)); k = R.random(); t = T1[a]; wide = t == 'u64'
            if k < .4: y = const(t); b = spell(y); wide = wide
            elif k < .6: y = wrap('s64', const(pick())); b = SV
            else: b = R.choice(list(V)); y = V[b]; wide = wide or T1[b] == 'u64'
            if k >= .6 and wide and not (TY[t][1] and TY[T1[b]][1]): continue
            break
        x = V[a]
        if b == SV: B += li(SV, y)
        if wide: x &= M; y &= M
        r = CMP[o](x, y)
        if R.random() < .5: a, b, o = b, a, {'<': '>', '>': '<', '<=': '>=', '>=': '<='}.get(o, o)
        B += [f'\tif {a} {o} {b}', f'\t  let {H} = acc', *li(T, 1 << q), add(H, T), f'\t  let acc = {H}', '\tendif']; acc += (1 << q) * r
    a = R.choice(list(V)); t = T1[a]; lo, hi = rng(t); down = R.random() < .5   # 型の端まで回る FOR
    s, e = (lo + 2, lo) if down else (hi - 2, hi)
    B += [f'\tfor {a} = {s} {"downto" if down else "to"} {e}', f'\t  let {H} = acc', *li(T, 8), add(H, T), f'\t  let acc = {H}', '\tnext']; V[a] = e; acc += 24
    B += [f'\tlet {SV} = acc']; h = acc
    for v in V: B += [mv(T, SV), add(SV, SV), add(SV, T), f'\tlet {T} = {v}', add(SV, T)]; h = h * 3 + V[v] & M
    B += [f'\treturn {SV}', 'endp']; body += B; want.append(wrap(rt, h) & M)
    main += {'x86': [f'\tpush {SV}', f'\tpush {SV}'], 'a64': [f'\tstr {SV}, [sp, #-16]!'], 'rv': ['\taddi sp, sp, -16', f'\tsd {SV}, 0(sp)']}[F]
size = 16 * N
if F == 'x86': main += ['\tmov eax, 1', '\tmov edi, 1', '\tmov rsi, rsp', f'\tmov edx, {size}', '\tsyscall', '\tmov eax, 60', '\tmov edi, 0', '\tsyscall']
elif F == 'a64': main += ['\tmov x0, #1', '\tmov x1, sp', f'\tmovz x2, #{size & 0xffff}', f'\tmovk x2, #{size >> 16}, lsl #16', '\tmov x8, #64', '\tsvc #0', '\tmov x0, #0', '\tmov x8, #93', '\tsvc #0']
else: main += ['\tli a0, 1', '\tmv a1, sp', f'\tli a2, {size}', '\tli a7, 64', '\tecall', '\tli a0, 0', '\tli a7, 93', '\tecall']
def build(d, src):
    p = lambda n: os.path.join(d, n)
    open(p('t.sx'), 'w').write('\n'.join(src) + '\n')
    tgt, pat = {'x86': ('x86_64', 'x86_64'), 'rv': ('riscv64', 'riscv64full'),
                'rvfar': ('riscv64_far', 'riscv64full'), 'a64': ('aarch64', 'aarch64')}[CPU]
    subprocess.run([HERE + '/saxx', HERE + '/syntax/struct.syn', f'{HERE}/target/{tgt}.tgt', p('t.sx'), '-o', p('t.s')], check=True)
    subprocess.run([AXX + '/caxx', f'{AXX}/patfile/{pat}.axx', p('t.s'), '-o', p('t.o')], check=True, stderr=subprocess.DEVNULL)
    subprocess.run((['ld'] if F == 'x86' else ['ld.lld', '-m', 'aarch64linux' if F == 'a64' else 'elf64lriscv', '-static', '-e', '_start']) + [p('t.o'), '-o', p('t')], check=True)
    return subprocess.run(([] if F == 'x86' else ['qemu-aarch64-static' if F == 'a64' else 'qemu-riscv64-static']) + [p('t')], check=True, stdout=subprocess.PIPE).stdout
with tempfile.TemporaryDirectory() as d: out = build(d, main + body + ['.endsection'])
got = [int.from_bytes(out[16*i:16*i+8], 'little') for i in range(N)][::-1]
bad = [i for i in range(N) if got[i] != want[i]]
for i in bad[:3]:
    k = body.index(next(l for l in body if l.startswith(f'proc case{i}(')))
    print('不一致:', next(l for l in main if f'call case{i}(' in l), '期待', want[i], '結果', got[i]); print('\n'.join(body[k:body.index('endp', k)]))
print(f'型 {CPU} 種{seed}: {N - len(bad)}/{N} 一致'); sys.exit(bool(bad) or len(out) != size)
