#!/usr/bin/env python3
"""ランダムな条件式を作り、Python で計算した真偽と、翻訳・アセンブル・実行した結果を比べる。
   使い方: randcond.py <axx のディレクトリ> <x86|rv|rvfar|a64> [種] [個数]"""
import random, subprocess, sys, os, tempfile
AXX, CPU = sys.argv[1], sys.argv[2]
seed = int(sys.argv[3]) if len(sys.argv) > 3 else 1
N = int(sys.argv[4]) if len(sys.argv) > 4 else 300
R = random.Random(seed)
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REG = {'x86': ['rax', 'rbx', 'rcx', 'rdx'], 'rv': ['t0', 't1', 't2', 't3'], 'rvfar': ['t0', 't1', 't2', 't3'],
       'a64': ['x9', 'x10', 'x11', 'x12']}[CPU]
M = (1 << 64) - 1
OPS = {'==': lambda a, b: a == b, '!=': lambda a, b: a != b, '<': lambda a, b: a < b, '<=': lambda a, b: a <= b,
       '>': lambda a, b: a > b, '>=': lambda a, b: a >= b,
       'u<': lambda a, b: a & M < b & M, 'u<=': lambda a, b: a & M <= b & M,
       'u>': lambda a, b: a & M > b & M, 'u>=': lambda a, b: a & M >= b & M}
VALS = [0, 1, -1, 2, -2, 5, 7, 100, -100]
if CPU != 'x86': VALS += [2047, 2048, -2049, 4095, 4096, -4095, -4096, 65536, 0x123456789a, -0x123456789a, (1 << 63) - 1]
def opnd(v):
    if R.random() < .3:
        n = R.choice(VALS); return str(n), n
    r = R.choice(REG); return r, v[r]
def cond(v, d):
    k = R.random()
    if d == 0 or k < .3:
        if R.random() < .1:
            r = R.choice(REG); return r, v[r] != 0
        (a, x), (b, y), o = opnd(v), opnd(v), R.choice(list(OPS))
        return f'{a} {o} {b}', OPS[o](x, y)
    if k < .5:
        s, t = cond(v, d - 1); return f'!({s})', not t
    (s, x), (t, y) = cond(v, d - 1), cond(v, d - 1)
    # 値だけの条件は括弧で囲まない（(hl) のようなオペランドと区別がつかないため）
    s, t = (q if q in REG else f'({q})' for q in (s, t))
    if k < .75: return f'{s} && {t}', x and y
    return f'{s} || {t}', x or y
def prec(v):                     # 括弧なし: && が || より強い
    c = [cond(v, 0) for _ in range(4)]
    return f'{c[0][0]} && {c[1][0]} || {c[2][0]} && {c[3][0]}', (c[0][1] and c[1][1]) or (c[2][1] and c[3][1])
src, want = ['.export _start', '.section .text', '_start:'], []
for i in range(N):
    v = {r: R.choice(VALS) for r in REG}
    s, t = prec(v) if i % 4 == 0 else cond(v, R.randint(0, 5))
    if CPU == 'x86':
        src += [f'\tmov {r}, {v[r]}' for r in REG] + ['\tmov r8, 0', f'\tif {s}', '\tmov r8, 1', '\tendif', '\tpush r8']
    elif CPU == 'a64':
        for r in REG: src += [f'\tmovz {r}, #{v[r] & 0xffff}'] + [f'\tmovk {r}, #{v[r] >> k & 0xffff}, lsl #{k}' for k in (16, 32, 48)]
        src += ['\tmov x19, #0', f'\tif {s}', '\tmov x19, #1', '\tendif', '\tstr x19, [sp, #-16]!']
    else:
        src += [f'\tli {r}, {v[r]}' for r in REG] + ['\tli s2, 0', f'\tif {s}', '\tli s2, 1', '\tendif', '\taddi sp, sp, -8', '\tsd s2, 0(sp)']
    want.append(bool(t))
if CPU == 'x86':
    src += ['\tmov eax, 1', '\tmov edi, 1', '\tmov rsi, rsp', f'\tmov edx, {8*N}', '\tsyscall', '\tmov eax, 60', '\tmov edi, 0', '\tsyscall']
elif CPU == 'a64':
    src += ['\tmov x0, #1', '\tmov x1, sp', f'\tmovz x2, #{16*N & 0xffff}', f'\tmovk x2, #{16*N >> 16}, lsl #16', '\tmov x8, #64', '\tsvc #0', '\tmov x0, #0', '\tmov x8, #93', '\tsvc #0']
else:
    src += ['\tli a0, 1', '\tmv a1, sp', f'\tli a2, {8*N}', '\tli a7, 64', '\tecall', '\tli a0, 0', '\tli a7, 93', '\tecall']
src.append('.endsection')
with tempfile.TemporaryDirectory() as d:
    p = lambda n: os.path.join(d, n)
    open(p('t.sx'), 'w').write('\n'.join(src) + '\n')
    tgt, pat = {'x86': ('x86_64', 'x86_64'), 'rv': ('riscv64', 'riscv64full'),
                'rvfar': ('riscv64_far', 'riscv64full'), 'a64': ('aarch64', 'aarch64')}[CPU]
    subprocess.run([HERE + '/saxx', HERE + '/syntax/struct.syn', f'{HERE}/target/{tgt}.tgt', p('t.sx'), '-o', p('t.s')], check=True)
    subprocess.run([AXX + '/caxx', f'{AXX}/patfile/{pat}.axx', p('t.s'), '-o', p('t.o')], check=True, stderr=subprocess.DEVNULL)
    subprocess.run((['ld'] if CPU == 'x86' else ['ld.lld', '-m', 'aarch64linux' if CPU == 'a64' else 'elf64lriscv', '-static', '-e', '_start']) + [p('t.o'), '-o', p('t')], check=True)
    out = subprocess.run(([] if CPU == 'x86' else ['qemu-aarch64-static' if CPU == 'a64' else 'qemu-riscv64-static']) + [p('t')], check=True, stdout=subprocess.PIPE).stdout
W = 16 if CPU == 'a64' else 8       # AArch64 の sp は 16 の倍数に保つ
got = [int.from_bytes(out[W*i:W*i+8], 'little') == 1 for i in range(N)][::-1]
conds = [l[4:] for l in src if l.startswith('\tif ')]
bad = [i for i in range(N) if got[i] != want[i]]
for i in bad[:5]: print('不一致:', conds[i], '期待', want[i], '結果', got[i])
print(f'{CPU} 種{seed}: {N - len(bad)}/{N} 一致'); sys.exit(bool(bad) or len(out) != W*N)
