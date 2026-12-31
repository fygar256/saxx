#!/usr/bin/env python3
"""ランダムな手続きを作り、引数の入れ替え・局所変数・条件・レジスタの保存の結果を Python の計算と比べる。
   使い方: randproc.py <axx のディレクトリ> <x86|rv|rvfar|a64> [種] [個数]"""
import random, subprocess, sys, os, tempfile
AXX, CPU = sys.argv[1], sys.argv[2]
seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
N = int(sys.argv[4]) if len(sys.argv) > 4 else 200
R = random.Random(seed); M = (1 << 64) - 1
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
F = 'rv' if CPU == 'rvfar' else CPU
AR = {'x86': 'rdi rsi rdx rcx r8 r9', 'rv': 'a0 a1 a2 a3 a4 a5 a6 a7', 'a64': 'x0 x1 x2 x3 x4 x5 x6 x7'}[F].split()
NMAX = 13                                                  # レジスタに収まらない引数はスタックで渡る
SV = {'x86': 'rbx', 'rv': 's1', 'a64': 'x19'}[F]           # 呼ばれた側が保存するレジスタ
H = {'x86': 'rax', 'rv': 't0', 'a64': 'x9'}[F]; T = {'x86': 'rcx', 'rv': 't1', 'a64': 'x10'}[F]
VALS = [0, 1, -1, 2, 5, 100, -100, 2047, 2048, -2049, 4095, 4096, 65536, 1 << 40, (1 << 63) - 1]
OPS = {'==': lambda a, b: a == b, '!=': lambda a, b: a != b, '<': lambda a, b: a < b, '<=': lambda a, b: a <= b,
       '>': lambda a, b: a > b, '>=': lambda a, b: a >= b, 'u<': lambda a, b: a & M < b & M, 'u>=': lambda a, b: a & M >= b & M}
def add(a, b): return f'\tadd {a}, {b}' if F == 'x86' else f'\tadd {a}, {a}, {b}'
def ld(r, v): return {'x86': f'\tmov {r}, {v}', 'rv': f'\tld {r}, {v}', 'a64': f'\tldr {r}, {v}'}[F]
def mv(a, b): return f'\t{"mv" if F == "rv" else "mov"} {a}, {b}'
def li(r, n):
    if F != 'a64': return [f'\t{"li" if F == "rv" else "mov"} {r}, {n}']
    return [f'\tmovz {r}, #{n & 0xffff}'] + [f'\tmovk {r}, #{n >> k & 0xffff}, lsl #{k}' for k in (16, 32, 48)]
def small(n): return n if F != 'x86' or -1 << 31 <= n < 1 << 31 else 7   # x86 の cmp に書ける数
def hashed(v):
    h = len(v)
    for x in v: h = h * 3 + x & M
    return h
body, main, want = [], ['.export _start', '.section .text', '_start:'], []
for k in range(NMAX + 1):                               # hash_k: 引数すべてで決まる値を返す
    body += [f'proc hash{k}({", ".join(f"p{i}" for i in range(k))})', f'\tuses {SV}'] + li(H, k) + li(SV, 12345)
    for i in range(k): body += [mv(T, H), add(H, H), add(H, T), ld(T, f'p{i}'), add(H, T)]
    body += [f'\treturn {H}', 'endp']
body += ['proc touch(p)'] + li(H, -1) + [ld(T, 'p'), {'x86': f'\tmov [{T}], {H}', 'rv': f'\tsd {H}, 0({T})', 'a64': f'\tstr {H}, [{T}]'}[F], 'endp']   # 大きい配列の端に書いても、ほかの変数を壊さない
for i in range(N):
    n = R.randint(0, NMAX); v = [R.choice(VALS) for _ in range(n)]
    env = {f'p{j}': v[j] for j in range(n)}
    main += [f'\tcall case{i}({", ".join(map(str, v))}) -> {SV}']
    big = R.random() < .15
    body += [f'proc case{i}({", ".join(env)})', f'\tuses {SV}', '\tlocal x, y, z' + (f', big[{R.choice([100, 600, 3000, 5000])}]' if big else '')]
    if big: body += [f'\tcall touch(&big) -> {H}'] + [ld(AR[j], f'p{j}') for j in range(min(n, len(AR)))]
    regs = {AR[j]: v[j] for j in range(min(n, len(AR)))}                 # 入った直後は引数のレジスタも読める
    s = R.choice(VALS); body += li(SV, s); regs[SV] = s
    def opnd(imm=True):
        r = R.random()
        if r < .2 and imm or not env and not regs:
            c = R.choice(VALS); return str(c), c
        d = regs if r < .65 or not env else env; q = R.choice(list(d)); return q, d[q]
    def cond():
        (a, p), (b, q), o = opnd(), opnd(), R.choice(list(OPS))
        if a.lstrip('-').isdigit(): p = small(p); a = str(p)
        if b.lstrip('-').isdigit(): q = small(q); b = str(q)
        return f'{a} {o} {b}', OPS[o](p, q)
    (c, t), (c2, t2) = cond(), cond()
    if R.random() < .5: c, t = f'{c} && {c2}', t and t2
    else: c, t = f'({c}) || !({c2})', t or not t2
    res = []
    body.append(f'\tif {c}')
    for br in range(2):
        m = R.randint(0, NMAX); a = [opnd() for _ in range(m)]
        if R.random() < .5 and n > 1:                      # 引数の入れ替えだけ。輪が必ずできる
            p = list(range(min(n, len(AR)))); R.shuffle(p); a = [(AR[q], v[q]) for q in p]
            if m > len(AR): a += [opnd() for _ in range(m - len(a))]
        body += [f'\t  call hash{len(a)}({", ".join(q for q, _ in a)}) -> x']; res.append(hashed([q for _, q in a]))
        body.append(['\telse', '\tendif'][br])
    x = res[0 if t else 1]
    # FOR の変数・上限・下限も局所変数
    a, b = R.randint(-3, 3), R.randint(-3, 5)
    down = R.random() < .5
    body += li(T, b) + [{'x86': f'\tmov y, {T}', 'rv': f'\tsd {T}, y', 'a64': f'\tstr {T}, y'}[F],
             f'\tfor z = {a} {"downto" if down else "to"} y', ld(H, 'x'), add(H, SV), ld(T, 'z'), add(H, T),
             {'x86': f'\tmov x, {H}', 'rv': f'\tsd {H}, x', 'a64': f'\tstr {H}, x'}[F], '\tnext', '\treturn x', 'endp']
    for z in (range(a, b - 1, -1) if down else range(a, b + 1)): x = x + s + z & M
    want.append(x)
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
print(f'手続き {CPU} 種{seed}: {N - len(bad)}/{N} 一致'); sys.exit(bool(bad) or len(out) != size)
