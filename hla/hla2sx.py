#!/usr/bin/env python3
"""hla2sx.py -- HLA のソースを、saxx（syntax/hla.syn・target/x86_64.tgt）の入力へ直す前処理器

    hla2sx.py 入力.hla [-o 出力.sx]

HLA は IA-32 の言語で、axx の x86_64.axx は 64 ビットなので、次のようにして 32 ビットの意味を保つ。
  - スタックは mmap で 4GB より下に取り、push・pop・call・ret を 4 バイト単位の命令列で書く。
    引数は [ebp+8] から、戻り番地は 4 バイトという IA-32 と同じ配置になる。
  - メモリの番地は r10d（条件の中では r12d〜r15d）で 32 ビットに切って作る。
  - 途中の値には r10〜r15 だけを使い、HLA のレジスタとフラグは壊さない。
誤りがあれば何も出力しない。未対応の書き方は、黙って読み飛ばさず誤りにする。
"""
import re, sys
from collections import namedtuple

class HlaError(Exception): pass
Tok = namedtuple('Tok', 'k v line')            # k: num str chr id op eof
Type = namedtuple('Type', 'name size cls')     # cls: u i x c b s p（符号なし 符号付き 16進 文字 真偽 文字列 ポインタ）
Op = namedtuple('Op', 'k size cls v off regs scope', defaults=(None, '', None, 0, (), None))
# k: reg(v=名前) imm(v=数, off=None) addr(v=ラベル, off) mem(v=ラベルか None, off, regs=((reg,倍率),...))

BASE = {n: Type(n, s, c) for n, s, c in [
    ('boolean', 1, 'b'), ('byte', 1, 'x'), ('char', 1, 'c'), ('int8', 1, 'i'), ('uns8', 1, 'u'),
    ('word', 2, 'x'), ('int16', 2, 'i'), ('uns16', 2, 'u'),
    ('dword', 4, 'x'), ('int32', 4, 'i'), ('uns32', 4, 'u'), ('string', 4, 's'), ('qword', 8, 'x')]}
R32 = ['eax', 'ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp', 'esp']
REGS = {r: 4 for r in R32}
REGS.update({r: 2 for r in 'ax bx cx dx si di bp sp'.split()})
REGS.update({r: 1 for r in 'al bl cl dl ah bh ch dh'.split()})
HIGH = {'ah', 'bh', 'ch', 'dh'}
SIZE = {1: 'BYTE', 2: 'WORD', 4: 'DWORD'}
FLAGS = set('@c @nc @o @no @z @nz @s @ns @a @na @ae @nae @b @nb @be @nbe @l @nl @g @ng @le @nle @ge @nge @e @ne @p @np @pe @po'.split())
CC = 'a ae b be c e g ge l le na nae nb nbe nc ne ng nge nl nle no np ns nz o p pe po s z'.split()
CANON = dict(c='b', nc='ae', nb='ae', nae='b', na='be', nbe='a', z='e', nz='ne', pe='p', po='np', nl='ge', nge='l', ng='le', nle='g')
cc = lambda c: CANON.get(c, c)
TWO = 'mov add sub adc sbb and or xor test xchg bt bts btr btc bsf bsr'.split()
SHIFT = {'shl': 'shl', 'sal': 'shl', 'shr': 'shr', 'sar': 'sar', 'rol': 'rol', 'ror': 'ror', 'rcl': 'rcl', 'rcr': 'rcr'}
ZERO = {n: n for n in 'cdq cwd cbw cwde clc stc cmc cld std nop lahf sahf'.split()}
STRING = {a + b for a in ('movs', 'cmps', 'scas', 'stos', 'lods') for b in 'bwd'}
UNSUP = {'try', 'foreach', 'class', 'union', 'record', 'macro', 'thunk', 'namespace', 'iterator', 'method', 'raise', 'unit'}

def lex(s):
    out, i, line = [], 0, 1
    n = len(s)
    def err(m): raise HlaError(f'{line}: {m}')
    def number(i):                              # $hex %2進 10進。_ は区切り
        for pat, base in ((r'\$[0-9A-Fa-f_]+', 16), (r'%[01_]+', 2), (r'[0-9][0-9_]*', 10)):
            m = re.compile(pat).match(s, i)
            if m:
                j = m.end()
                if base == 10 and re.compile(r'\.[0-9]').match(s, j): err('実数はまだ扱えません')
                return int(m[0].lstrip('$%').replace('_', ''), base), j
        return None, i
    while i < n:
        c = s[i]
        if c == '\n': line += 1; i += 1; continue
        if c.isspace(): i += 1; continue
        if s.startswith('//', i):
            while i < n and s[i] != '\n': i += 1
            continue
        if s.startswith('/*', i):
            j = s.find('*/', i + 2)
            if j < 0: err('注釈が閉じていません')
            line += s.count('\n', i, j); i = j + 2; continue
        if c == '"' or (c == '#' and i + 1 < n and s[i+1] in '$%0123456789'):   # "…"、#13、"…" #13 #10
            buf, lit = b'', c == '"'
            if lit:
                i += 1
                while True:
                    if i >= n or s[i] == '\n': err('文字列が閉じていません')
                    if s[i] == '"':
                        if s.startswith('""', i): buf += b'"'; i += 2; continue
                        i += 1; break
                    buf += s[i].encode('utf-8'); i += 1
            else: v, i = number(i + 1); buf = bytes([v & 255])
            if out and out[-1].k in ('str', 'chr'):
                p = out.pop(); out.append(Tok('str', (p.v if p.k == 'str' else bytes([p.v])) + buf, p.line))
            else: out.append(Tok('str', buf, line) if lit else Tok('chr', buf[0], line))
            continue
        if c == "'":
            if s.startswith("''''", i): out.append(Tok('chr', 39, line)); i += 4; continue
            if i + 2 < n and s[i+2] == "'": out.append(Tok('chr', s[i+1].encode('utf-8')[0], line)); i += 3; continue
            err('文字定数の形が正しくありません')
        if s.startswith('#{', i) or s.startswith('}#', i): out.append(Tok('op', s[i:i+2], line)); i += 2; continue
        v, j = number(i)
        if v is not None: out.append(Tok('num', v, line)); i = j; continue
        m = re.compile(r'[@#]?[A-Za-z_]\w*(\.[A-Za-z_]\w*)*').match(s, i)
        if m: out.append(Tok('id', m[0].lower(), line)); i = m.end(); continue
        for o in (':=', '..', '<<', '>>', '<>', '<=', '>=', '==', '!=', '&&', '||'):
            if s.startswith(o, i): out.append(Tok('op', o, line)); i += 2; break
        else:
            if c not in '()[]{}:;,=<>+-*/&|!^?.': err(f"読めない文字 '{c}' です")
            out.append(Tok('op', c, line)); i += 1
    return out + [Tok('eof', '', line)]

class Proc:
    def __init__(s, name, up): s.name, s.up, s.params, s.sym, s.opts, s.returns = name, up, [], {}, set(), None; s.locals = s.parms = 0; s.labels = {}; s.used = []
Param = namedtuple('Param', 'mode name type reg')

class Compiler:
    def __init__(s, text):
        s.t, s.i = lex(text), 0
        s.out, s.data, s.nlab, s.blocks, s.cond_reg = [], [], 0, [], 12
        s.types, s.strings = dict(BASE), {}
        s.main = s.cur = None; s.endlab = None
    # ---- 字句の読み取り ----
    @property
    def p(s): return s.t[s.i]
    def err(s, m, line=None): raise HlaError(f'{line or s.p.line}: {m}')
    def next(s): t = s.t[s.i]; s.i += 1; return t
    def at(s, *v): return s.p.k in ('op', 'id') and s.p.v in v
    def peek(s, n=1): return s.t[min(s.i + n, len(s.t) - 1)]
    def eat(s, *v):
        if s.at(*v): return s.next().v
    def need(s, v):
        if not s.at(v): s.err(f"'{v}' が要ります（'{s.p.v if not isinstance(s.p.v, bytes) else '文字列'}' がありました）")
        return s.next().v
    def ident(s):
        if s.p.k != 'id': s.err('名前が要ります')
        return s.next().v
    def emit(s, *l): s.out += ['\t' + x for x in l]
    def label(s, l): s.out.append(l + ':')
    def newlab(s): s.nlab += 1; return f'_H{s.nlab}'
    # ---- 名前 ----
    def lookup(s, n):
        q = s.cur
        while q:
            if n in q.sym: return q, q.sym[n]
            q = q.up
        return None, None
    def reserved(s, n):
        if n in REGS or n in BASE or n in STMTS or '.' in n or n[0] in '@#' or s.isinstr(n) or n in ('true', 'false', 'in', 'not', 'type', 'then', 'do', 'to', 'dup', 'div', 'mod'):
            s.err(f"'{n}' は予約語なので、名前に使えません")
    def define(s, n, v):
        s.reserved(n)
        if n in s.cur.sym: s.err(f"'{n}' は 2 度宣言されています")
        s.cur.sym[n] = v
    def asmname(s, n): return f'h_{s.cur.name}_{n}'
    # ---- 定数式 ----
    def const(s, lv=0):
        LV = [('|',), ('^',), ('&',), ('=', '==', '<>', '!=', '<', '<=', '>', '>='), ('<<', '>>'), ('+', '-'), ('*', 'div', 'mod')]
        if lv == len(LV):
            if s.eat('-'): return -s.const(lv)
            if s.eat('+'): return s.const(lv)
            if s.eat('!'): v = s.const(lv); return (not v) if isinstance(v, bool) else ~v
            if s.eat('('): v = s.const(); s.need(')'); return v
            t = s.next()
            if t.k in ('num', 'chr'): return t.v
            if t.k == 'str' or s.isstr(t):                          # "abc" nl のように並べた文字列の定数はつながる
                v = t.v if t.k == 'str' else s.lookup(t.v)[1][1]
                while s.p.k == 'str' or s.isstr(s.p): u = s.next(); v += u.v if u.k == 'str' else s.lookup(u.v)[1][1]
                return v
            if t.v == 'true': return True
            if t.v == 'false': return False
            if t.v == '@size':
                s.need('('); n = s.ident(); s.need(')')
                if n in s.types: return s.types[n].size
                q, v = s.lookup(n)
                if v and v[0] in ('static', 'local'): return v[2].size * v[3]
                s.err(f"@size: '{n}' の大きさが分かりません")
            q, v = s.lookup(t.v)
            if v and v[0] == 'const': return v[1]
            s.i -= 1; s.err(f"定数が要ります（'{t.v}' は定数ではありません）")
        a = s.const(lv + 1)
        while s.at(*LV[lv]):
            o = s.next().v; b = s.const(lv + 1)
            if isinstance(a, bytes) != isinstance(b, bytes): s.err('文字列と数は計算できません')
            if o == '+': a = a + b; continue
            if isinstance(a, bytes) and o not in LV[3]: s.err('文字列には + と比較だけが使えます')
            if o in ('div', 'mod') and b == 0: s.err('0 で割っています')
            div = lambda x, y: abs(x) // abs(y) * (1 if (x < 0) == (y < 0) else -1)
            a = {'|': lambda: a | b, '^': lambda: a ^ b, '&': lambda: a & b, '=': lambda: a == b, '==': lambda: a == b,
                 '<>': lambda: a != b, '!=': lambda: a != b, '<': lambda: a < b, '<=': lambda: a <= b, '>': lambda: a > b,
                 '>=': lambda: a >= b, '<<': lambda: a << b, '>>': lambda: a >> b, '-': lambda: a - b, '*': lambda: a * b,
                 'div': lambda: div(a, b), 'mod': lambda: a - b * div(a, b)}[o]()
        return a
    def isstr(s, t): v = s.lookup(t.v)[1] if t.k == 'id' else None; return bool(v) and v[0] == 'const' and isinstance(v[1], bytes)
    # ---- オペランド ----
    def strlit(s, b):                           # HLA の文字列: 最大長・長さの後ろに文字、4 の倍数まで 0
        if b not in s.strings:
            l = s.strings[b] = f'_Hs{len(s.strings)}'
            body = b + b'\0' * (4 - len(b) % 4)
            s.strdata = getattr(s, 'strdata', []) + ['\t.align 4', f'\t.dd {len(b)}, {len(b)}', l + ':', '\t.db ' + ','.join(map(str, body))]
        return s.strings[b]
    def brackets(s, off, regs):                 # [ ... ][ ... ] を足し込む
        regs = list(regs)
        while s.eat('['):
            sign = 1
            while True:
                if s.eat('-'): sign = -sign; continue
                if s.eat('+'): continue
                t, u, w = s.p, s.peek(), s.peek(2)
                if t.k == 'id' and t.v in REGS:
                    if REGS[t.v] != 4 or sign < 0: s.err('番地には 32 ビットのレジスタを足す形だけが書けます')
                    s.next(); k = 1
                    if s.eat('*'): k = s.const(7)
                    regs.append((t.v, k))
                elif t.k == 'num' and u.v == '*' and w.v in REGS: s.next(); s.next(); s.next(); regs.append((w.v, t.v))
                else: off += sign * s.const(6)
                if regs and regs[-1][1] not in (1, 2, 4, 8): s.err('倍率は 1・2・4・8 です')
                sign = 1
                if s.eat(']'): break
                if not s.at('+', '-'): s.err("']' が要ります")
        if sum(r == 'esp' for r, k in regs) > 1 or ('esp', 1) not in regs and any(r == 'esp' for r, k in regs): s.err('esp に倍率は付けられません')
        return off, tuple(regs)
    def operand(s):
        t = s.p
        if s.at('(') and s.peek().v == 'type':                  # (type 型 オペランド)
            s.next(); s.next(); ty = s.typename(); o = s.operand(); s.need(')')
            if o.k == 'reg' and o.size != ty.size: s.err('レジスタと型の大きさが違います')
            return o._replace(size=ty.size, cls=ty.cls)
        if s.at('&'):
            s.next(); n = s.ident(); q, v = s.lookup(n)
            if v and v[0] == 'static': off, r = s.brackets(0, ()); return Op('addr', 4, 'p', v[1], off) if not r else s.err('& に添字のレジスタは書けません')
            if v and v[0] == 'proc': return Op('addr', 4, 'p', v[1])
            if v: s.err(f"'&{n}' は書けません。静的な変数・手続き・ラベルだけです")
            return Op('addr', 4, 'p', s.userlabel(n))
        if s.at('['): off, r = s.brackets(0, ()); return Op('mem', None, '', None, off, r)
        if t.k == 'id':
            if t.v in REGS:
                s.next(); return Op('reg', REGS[t.v], '', t.v)
            q, v = s.lookup(t.v)
            if v and v[0] in ('static', 'local'):
                s.next()
                if v[0] == 'static': off, r = s.brackets(0, ()); return Op('mem', v[2].size, v[2].cls, v[1], off, r)
                if q is not s.cur: s.err(f"'{t.v}' は外側の手続きの局所変数です（display はまだ扱えません）")
                off, r = s.brackets(v[1], (('ebp', 1),)); return Op('mem', v[2].size, v[2].cls, None, off, r)
            if v and v[0] == 'regparm': s.next(); return Op('reg', v[2].size, v[2].cls, v[1])
            if s.peek().v == '(' and (v and v[0] == 'proc' or s.isinstr(t.v)):   # 命令の合成 mov( mov( 0, eax ), ebx )
                r = s.instruction()
                if r is None: s.err(f"'{t.v}' は値を返しません")
                return r
        v = s.const()
        if isinstance(v, bytes): return Op('addr', 4, 's', s.strlit(v))
        return Op('imm', None, 'c' if t.k == 'chr' else 'b' if isinstance(v, bool) else '', int(v))
    def imm(s, v, size):
        b = 8 * size
        if not -(1 << b - 1) <= v < 1 << b: s.err(f'{v} は {size} バイトに入りません')
        return v - (1 << b) if v >= 1 << b - 1 else v
    def addr(s, o, r='r10', direct=True):       # メモリの番地を作り、'[...]' を返す。フラグは変えない
        d = f'{o.off:+d}' if o.off else ''
        if direct and o.v is None and len(o.regs) == 1 and o.regs[0][1] == 1 and (not d or o.regs[0][0] in ('ebp', 'esp')):
            return f'[r{o.regs[0][0][1:]}{d}]'
        s.emit(f'mov {r}d, {o.v}{d}' if o.v else f'mov {r}d, {s.imm(o.off, 4)}')
        for g, k in o.regs: s.emit(f'lea {r}, [rsp+{r}*1]' if g == 'esp' else f'lea {r}, [{r}+r{g[1:]}*{k}]')
        if o.regs: s.emit(f'mov {r}d, {r}d')
        return f'[{r}]'
    def memtext(s, o, reg):                     # ah などは REX と一緒に使えないので、番地の作り方を変える
        if reg in HIGH:
            if o.v and not o.regs: return f'[rip+{o.v}{o.off:+d}]'
            a = s.addr(o)
            if a == '[r10]': s.err(f'{reg} とこの形の番地は一緒に使えません。al などを使ってください')
            return a
        return s.addr(o)
    def sized(s, a, b, what):
        z = a.size or b.size
        if not z: s.err(f'{what}: 大きさが決まりません。(type dword [...]) のように書いてください')
        if a.size and b.size and a.size != b.size: s.err(f'{what}: 左右の大きさが違います（{a.size} と {b.size} バイト）')
        if z not in SIZE: s.err(f'{what}: {z} バイトのオペランドは扱えません')
        return z
    def immtext(s, o, z):
        if o.k == 'imm': return str(s.imm(o.v, z))
        if z != 4: s.err('番地は 4 バイトです')
        return f'{o.v}{o.off:+d}' if o.off else o.v
    TMP = {1: 'r11b', 2: 'r11w', 4: 'r11d'}
    def two(s, op, a, b):                       # Intel の順（a: 先、b: 元）
        z = s.sized(a, b, op)
        if a.k in ('imm', 'addr'): s.err(f'{op}: 定数は変えられません' if op != 'cmp' else 'cmp: 左に定数は書けません')
        if a.k == 'mem' and b.k == 'mem':
            if op != 'mov': s.err(f'{op}: メモリどうしは書けません')
            s.emit(f'mov {s.TMP[z]}, {s.addr(b)}'); s.emit(f'mov {s.addr(a)}, {s.TMP[z]}'); return
        if b.k in ('imm', 'addr'):
            v = s.immtext(b, z)
            s.emit(f'{op} {SIZE[z]} {s.addr(a)}, {v}' if a.k == 'mem' else f'{op} {a.v}, {v}'); return
        x = s.memtext(a, b.v) if a.k == 'mem' else a.v
        y = s.memtext(b, a.v) if b.k == 'mem' else b.v
        s.emit(f'{op} {x}, {y}')
    # ---- スタック（4 バイト単位。フラグを変えないよう lea を使う） ----
    def push(s, x, z=4): s.emit(f'lea rsp, [rsp-{z}]', f'mov [rsp], {x}')
    def pop(s, x, z=4): s.emit(f'mov {x}, [rsp]', f'lea rsp, [rsp+{z}]')
    def pushop(s, o, z=None):
        z = o.size or z or 4
        if o.k == 'reg':
            if z == 1: s.err('1 バイトのレジスタは push できません')
            if o.v in ('esp', 'sp'): s.emit('mov r11d, esp'); return s.push(s.TMP[z], z)
            return s.push(o.v, z)
        if o.k == 'mem':
            if z not in (2, 4): s.err('push できるのは 2 か 4 バイトです')
            s.emit(f'mov {s.TMP[z]}, {s.addr(o)}'); return s.push(s.TMP[z], z)
        s.emit(f'lea rsp, [rsp-{z}]', f'mov {SIZE[z]} [rsp], {s.immtext(o, z)}')
    def call(s, target):
        l = s.newlab(); s.emit('lea rsp, [rsp-4]', f'mov DWORD [rsp], {l}', f'jmp {target}'); s.label(l)
    def ret(s, n=0): s.emit('mov r11d, [rsp]', f'lea rsp, [rsp+{4 + n}]', 'jmp r11')
    # ---- 引数 ----
    def args(s):                                # ( a, b, ... ) を字句の列に分ける
        s.need('('); r, d, st = [], 0, s.i
        if s.eat(')'): return r
        while True:
            if s.p.k == 'eof': s.err("')' が要ります")
            if s.at('(', '[', '{'): d += 1
            elif s.at(')', ']', '}'):
                if d == 0:
                    r.append(s.t[st:s.i]); s.next(); return r
                d -= 1
            elif s.at(',') and d == 0: r.append(s.t[st:s.i]); st = s.i + 1
            s.next()
    def sub(s, toks, f):
        if not toks: s.err('オペランドが空です')
        save = s.t, s.i; s.t, s.i = toks + [Tok('eof', '', toks[-1].line)], 0
        r = f()
        if s.p.k != 'eof': s.err(f"余分な '{s.p.v}' があります")
        s.t, s.i = save; return r
    def ops(s, name, *counts):
        a = s.args()
        if len(a) not in counts: s.err(f'{name}: オペランドの数が違います')
        r = [s.sub(x, s.operand) for x in a]
        return r
    def isinstr(s, n):
        return (n in TWO or n in SHIFT or n in ZERO or n in STRING or n in
                ('cmp', 'lea', 'movzx', 'movsx', 'mul', 'imul', 'intmul', 'div', 'idiv', 'mod', 'imod', 'inc', 'dec', 'neg', 'not', 'push', 'pop',
                 'pushd', 'pushw', 'pushad', 'popad', 'pushfd', 'popfd', 'jmp', 'call', 'ret', 'int', 'bswap', 'loop', 'leave', 'stdout.put', 'stdout.puts',
                 'stdout.newln', 'stdout.putc', 'stdout.puti8', 'stdout.puti16', 'stdout.puti32', 'stdout.putu8', 'stdout.putu16', 'stdout.putu32',
                 'stdout.puth8', 'stdout.puth16', 'stdout.puth32', 'stdout.putb', 'stdout.putw', 'stdout.putd', 'os.exitp')
                or n.startswith(('rep.', 'repe.', 'repz.', 'repne.', 'repnz.')) or n[:1] == 'j' and n[1:] in CC
                or n[:3] == 'set' and n[3:] in CC or n[:4] == 'cmov' and n[4:] in CC)
    def userlabel(s, n):
        q = s.cur; q.used.append((n, s.p.line)); return f'h_{q.name}_L_{n}'
    def noargs(s):
        if s.at('('):
            if s.args(): s.err('オペランドは書けません')
    def instruction(s):
        n = s.ident(); q, sym = s.lookup(n)
        if sym and sym[0] == 'proc': return s.hllcall(sym[2])
        if not s.isinstr(n):
            if n in UNSUP or n[0] == '#': s.err(f"'{n}' はまだ扱えません")
            s.err(f"'{n}' という命令も手続きもありません")
        if n in TWO:
            a, b = s.ops(n, 2)
            if n in ('bsf', 'bsr') and (b.k != 'reg' or b.size != 4): s.err(f'{n}: 行き先は 32 ビットのレジスタです')
            if n in ('bt', 'bts', 'btr', 'btc') and b.k == 'mem': s.err(f'{n}: メモリはまだ扱えません')
            if n == 'test' and b.k in ('imm', 'addr') or n == 'test' and a.k == 'mem': a, b = b, a
            if n == 'xchg' and (a.k == 'mem' or b.k == 'mem' or a.size == 1):
                z = s.sized(a, b, n)
                if a.k == 'mem': a, b = b, a
                if a.k != 'reg': s.err('xchg: 一方はレジスタです')
                t = Op('reg', z, '', s.TMP[z])
                if b.k == 'reg':
                    if a.v in HIGH or b.v in HIGH:            # REX の付くレジスタと ah は一緒に使えないので、8 ビットずつの xor で入れ替える
                        s.emit('pushfq', f'xor {a.v}, {b.v}', f'xor {b.v}, {a.v}', f'xor {a.v}, {b.v}', 'popfq') if a.v != b.v else None
                    else: s.emit(f'mov {t.v}, {a.v}', f'mov {a.v}, {b.v}', f'mov {b.v}, {t.v}')
                else:
                    if a.v in HIGH: s.err('xchg: ah などとメモリはまだ扱えません')
                    m = s.addr(b); s.emit(f'mov {t.v}, {m}', f'mov {m}, {a.v}', f'mov {a.v}, {t.v}')
                return b
            s.two(n, b, a); return b
        if n == 'cmp': a, b = s.ops(n, 2); s.two('cmp', a, b); return a
        if n == 'lea':
            a, b = s.ops(n, 2); m, r = (a, b) if b.k == 'reg' else (b, a)
            if m.k != 'mem' or r.k != 'reg' or r.size != 4: s.err('lea: メモリと 32 ビットのレジスタを書きます')
            s.addr(m, direct=False); s.emit(f'mov {r.v}, r10d'); return r
        if n in ('movzx', 'movsx'):
            a, b = s.ops(n, 2)
            if b.k != 'reg' or not a.size or a.size >= b.size or a.k not in ('reg', 'mem'): s.err(f'{n}: 小さい値から大きいレジスタへの形だけです')
            x = a.v
            if a.k == 'mem': x = s.TMP[a.size]; s.emit(f'mov {x}, {s.addr(a)}')
            if b.size == 4: s.emit(f'{n} {b.v}, {x}')
            else: s.emit(f'{n} r11d, {x}', f'mov {b.v}, r11w') if x not in HIGH else s.err(f'{n}: ah などから 16 ビットへはまだ扱えません')
            return b
        if n in ('mul', 'imul', 'div', 'idiv', 'mod', 'imod'):
            a = s.args()
            if not 1 <= len(a) <= 2: s.err(f'{n}: オペランドの数が違います')
            o = s.sub(a[0], s.operand)
            dv = n in ('div', 'idiv', 'mod', 'imod')
            acc = {''.join(str(t.v) for t in a[1])} if len(a) == 2 else None
            names = {1: 'ax', 2: 'dx:ax', 4: 'edx:eax'} if dv else {1: 'al', 2: 'ax', 4: 'eax'}
            if acc:
                z = [k for k, v in names.items() if v in acc]
                if not z: s.err(f"{n}: 2 つ目は {'・'.join(names.values())} のどれかです")
                if o.size and o.size != z[0]: s.err(f'{n}: 左右の大きさが違います')
                o = o._replace(size=z[0])
            if not o.size: s.err(f'{n}: 大きさが決まりません')
            z = o.size; x = o.v
            if o.k == 'mem': x = f'{SIZE[z]} {s.addr(o)}'
            elif o.k != 'reg': x = s.TMP[z]; s.emit(f'mov {x}, {s.immtext(o, z)}')
            s.emit(f"{ {'mod': 'div', 'imod': 'idiv'}.get(n, n)} {x}")
            r = {1: 'ah', 2: 'dx', 4: 'edx'}[z] if n in ('mod', 'imod') else {1: 'al', 2: 'ax', 4: 'eax'}[z]
            return Op('reg', REGS[r], '', r)
        if n == 'intmul':
            o = s.ops(n, 2, 3); d = o[-1]
            if d.k != 'reg' or d.size != 4: s.err('intmul: 行き先は 32 ビットのレジスタだけです')
            if o[0].k in ('imm', 'addr'):
                x = d if len(o) == 2 else o[1]
                if x.k not in ('reg', 'mem') or x.size not in (None, 4): s.err('intmul: オペランドが正しくありません')
                y = x.v
                if x.k == 'mem': y = 'r11d'; s.emit(f'mov r11d, {s.addr(x)}')
                s.emit(f'imul {d.v}, {y}, {s.immtext(o[0], 4)}')
            elif len(o) == 2: s.sized(d, o[0], n); s.emit(f'imul {d.v}, {s.addr(o[0]) if o[0].k == "mem" else o[0].v}')
            else: s.err('intmul: 3 つの形は、先頭が定数のときだけです')
            return d
        if n in SHIFT:
            c, d = s.ops(n, 2)
            if c.k != 'imm' and not (c.k == 'reg' and c.v == 'cl'): s.err(f'{n}: 回数は定数か cl です')
            z = d.size or s.err(f'{n}: 大きさが決まりません')
            s.emit(f"{SHIFT[n]} {d.v if d.k == 'reg' else SIZE[z] + ' ' + s.addr(d)}, {c.v}"); return d
        if n in ('inc', 'dec', 'neg', 'not'):
            d, = s.ops(n, 1); z = d.size or s.err(f'{n}: 大きさが決まりません')
            if d.k not in ('reg', 'mem'): s.err(f'{n}: 定数は変えられません')
            s.emit(f"{n} {d.v if d.k == 'reg' else SIZE[z] + ' ' + s.addr(d)}"); return d
        if n == 'bswap': d, = s.ops(n, 1); s.emit(f'bswap {d.v}'); return d
        if n in ('push', 'pushd', 'pushw'):
            o, = s.ops(n, 1); s.pushop(o, 2 if n == 'pushw' else 4); return o
        if n == 'pop':
            o, = s.ops(n, 1); z = o.size or 4
            if z not in (2, 4) or o.k not in ('reg', 'mem'): s.err('pop: 2 か 4 バイトのレジスタかメモリです')
            if o.k == 'reg': 
                if o.v == 'esp': s.emit('mov esp, [rsp]')
                else: s.pop(o.v, z)
            else: s.pop(s.TMP[z], z); s.emit(f'mov {s.addr(o)}, {s.TMP[z]}')
            return o
        if n == 'pushad':
            s.noargs(); s.emit('mov r11d, esp')
            for r in 'eax ecx edx ebx r11d ebp esi edi'.split(): s.push(r)
            return
        if n == 'popad':
            s.noargs()
            for r in 'edi esi ebp r11d ebx edx ecx eax'.split(): s.pop(r)
            return
        if n == 'pushfd': s.noargs(); s.emit('pushfq', 'pop r11'); s.push('r11d'); return
        if n == 'popfd': s.noargs(); s.pop('r11d'); s.emit('push r11', 'popfq'); return
        if n == 'leave': s.noargs(); s.emit('mov esp, ebp'); s.pop('ebp'); return
        if n in ZERO: s.noargs(); s.emit(n); return
        if n in STRING: s.noargs(); s.emit(n); return
        if '.' in n and n.split('.')[0].startswith('rep'):
            a, b = n.split('.', 1); s.noargs()
            if b not in STRING: s.err(f"'{n}' という命令はありません")
            s.emit(f"{ {'repz': 'repe', 'repnz': 'repne'}.get(a, a)} {b}"); return
        if n[:3] == 'set' and n[3:] in CC:
            d, = s.ops(n, 1)
            if d.size not in (None, 1) or d.k not in ('reg', 'mem'): s.err(f'{n}: 1 バイトのオペランドです')
            s.emit(f"set{cc(n[3:])} {d.v if d.k == 'reg' else 'BYTE ' + s.addr(d)}"); return d
        if n[:4] == 'cmov' and n[4:] in CC:
            a, b = s.ops(n, 2)
            if b.k != 'reg' or b.size != 4 or a.k not in ('reg', 'mem') or a.size not in (None, 4): s.err(f'{n}: 32 ビットのレジスタへの形だけです')
            x = a.v
            if a.k == 'mem': x = 'r11d'; s.emit(f'mov r11d, {s.addr(a)}')
            s.emit(f'cmov{cc(n[4:])} {b.v}, {x}'); return b
        if n == 'ret':
            k = 0
            if s.at('('):
                a = s.args(); k = s.sub(a[0], s.const) if a else 0
            s.ret(k); return
        if n == 'int': a = s.args(); s.emit(f'int {s.sub(a[0], s.const)}'); return
        if n in ('jmp', 'call') or n[:1] == 'j' or n == 'loop':
            par = bool(s.eat('('))
            q, v = (None, None) if s.p.k != 'id' else s.lookup(s.p.v)
            if s.p.k == 'id' and s.p.v not in REGS and not (v and v[0] in ('static', 'local', 'regparm')) and s.p.v != 'type':
                name = s.ident(); tgt = v[1] if v and v[0] == 'proc' else s.truefalse.get(name) or s.userlabel(name); pr = v[2] if v and v[0] == 'proc' else None
            else:
                if n not in ('jmp', 'call'): s.err(f'{n}: ラベルが要ります')
                o = s.operand(); pr = None
                if o.size not in (None, 4) or o.k not in ('reg', 'mem'): s.err(f'{n}: 32 ビットのレジスタかメモリです')
                s.emit(f"mov r11d, {o.v if o.k == 'reg' else s.addr(o)}"); tgt = 'r11'
            if par: s.need(')')
            if n == 'call':
                s.call(tgt); return Op('reg', REGS[pr.returns], '', pr.returns) if pr and pr.returns else None
            s.emit(f'jmp {tgt}' if n == 'jmp' else f'loop {tgt}' if n == 'loop' else f'j{cc(n[1:])} {tgt}'); return
        if n == 'os.exitp':
            o, = s.ops(n, 1); s.emit(f'mov r11d, {s.immtext(o, 4)}' if o.k == 'imm' else f'mov r11d, {o.v if o.k == "reg" else s.addr(o)}', 'mov edi, r11d', 'mov eax, 60', 'syscall'); return
        return s.stdout(n)
    truefalse = {}
    # ---- 標準出力（よく使うものだけ。レジスタとフラグは保つ） ----
    def value32(s, o, cls):                     # 値を r11d へ、型に合わせて広げて入れる
        z = o.size or 4
        if o.k in ('imm', 'addr'): s.emit(f'mov r11d, {s.immtext(o, 4)}'); return
        if z not in SIZE: s.err('この大きさの値は表示できません')
        x = o.v
        if o.k == 'mem': x = s.TMP[z]; s.emit(f'mov {x}, {s.addr(o)}')
        elif x in HIGH: s.emit(f'mov [rsp-4], {x}', 'mov r11b, [rsp-4]'); x = 'r11b'
        s.emit(f'mov r11d, {x}' if z == 4 else f"{'movsx' if cls == 'i' else 'movzx'} r11d, {x}") if (o.k, z) != ('mem', 4) else None
    def show(s, o, cls, z=None):
        z = z or o.size or 4
        if cls == 's':
            if o.k == 'addr': s.emit(f'mov r10d, {s.immtext(o, 4)}')
            else: s.value32(o, 'x'); s.emit('mov r10d, r11d')
            s.emit('call _h_puts'); return
        if o.size and o.k == 'mem' and o.size in (1, 2): z = o.size
        s.value32(o, cls)
        if cls == 'b':
            a, b = s.newlab(), s.newlab()
            s.emit(f'mov r10d, {s.strlit(b"true")}', 'pushfq', 'cmp r11d, 0', f'jne {a}', f'mov r10d, {s.strlit(b"false")}')
            s.label(a); s.emit('popfq', 'call _h_puts'); return
        if cls in 'xp': s.emit(f'mov r12d, {2 * z}')
        s.emit({'i': 'call _h_puti', 'u': 'call _h_putu', 'c': 'call _h_putc', 'x': 'call _h_puth', 'p': 'call _h_puth'}[cls])
    def stdout(s, n):
        s.runtime = True
        if n == 'stdout.newln':
            s.noargs(); s.emit('mov r11d, 10', 'call _h_putc'); return
        if n == 'stdout.put':
            for a in s.args():
                if len(a) == 1 and a[0].k == 'id' and a[0].v == 'nl': s.emit('mov r11d, 10', 'call _h_putc'); continue
                if len(a) == 1 and a[0].k == 'str' and not a[0].v: continue
                if any(t.v == ':' and t.k == 'op' for t in a): s.err('stdout.put の桁数の指定はまだ扱えません')
                o = s.sub(a, s.operand)
                if o.k == 'mem' and not o.size: s.err('stdout.put: 型が決まりません')
                s.show(o, o.cls or ('i' if o.k == 'imm' else 'x'))
            return
        o, = s.ops(n, 1)
        k = n[10:]
        if k == 's': s.show(o, 's'); return
        if k == 'c': s.show(o, 'c'); return
        cls, z = {'b': ('x', 1), 'w': ('x', 2), 'd': ('x', 4)}.get(k) or ({'i': 'i', 'u': 'u', 'h': 'x'}[k[0]], int(k[1:]) // 8)
        if o.size and o.size != z: s.err(f'{n}: 大きさが違います')
        s.show(o._replace(size=z) if o.k != 'imm' else Op('imm', None, '', o.v & (1 << 8*z) - 1) if cls == 'x' else o, cls, z)
    runtime = False
    # ---- 手続きの呼び出し ----
    def hllcall(s, pr):
        line = s.p.line
        a = s.args() if s.at('(') else []
        if len(a) != len(pr.params): s.err(f"'{pr.name}' の引数は {len(pr.params)} 個です（{len(a)} 個ありました）", line)
        pairs = list(zip(pr.params, a)); st = [x for x in pairs if not x[0].reg]
        for prm, toks in (st if 'pascal' in pr.opts else st[::-1]): s.sub(toks, lambda: s.passarg(prm))
        for prm, toks in pairs:
            if prm.reg: s.sub(toks, lambda: s.passreg(prm))
        s.call(pr.label)
        if 'cdecl' in pr.opts and pr.parms: s.emit(f'lea rsp, [rsp+{pr.parms}]')
        return Op('reg', REGS[pr.returns], '', pr.returns) if pr.returns else None
    def reference(s, prm):                      # 参照渡し: 番地を r10d へ
        n = s.p.v if s.p.k == 'id' else None
        q, v = s.lookup(n) if n else (None, None)
        if v and v[0] == 'local' and v[4] and s.peek().k == 'eof':     # 自分も参照で受け取った引数は、番地をそのまま渡す
            o = s.operand(); s.emit(f'mov r10d, {s.addr(o)}'); return
        o = s.operand()
        if o.k != 'mem': s.err(f"参照渡しの引数 '{prm.name}' にはメモリが要ります")
        if prm.type and o.size and o.size != prm.type.size: s.err(f"引数 '{prm.name}' と大きさが違います")
        s.addr(o, direct=False)
    def passarg(s, prm):
        if prm.mode == 'var': s.reference(prm); s.push('r10d'); return
        o, z = s.operand(), prm.type.size
        if o.size and o.size != z: s.err(f"引数 '{prm.name}' と大きさが違います（{z} バイトの所に {o.size} バイト）")
        if o.k in ('imm', 'addr'): s.immtext(o, z); s.emit('lea rsp, [rsp-4]', f'mov DWORD [rsp], {s.immtext(o, z)}'); return
        if o.k == 'reg' and z == 4: s.pushop(o); return
        if o.k == 'reg' and o.v in HIGH: s.emit('lea rsp, [rsp-4]', 'mov DWORD [rsp], 0', f'mov [rsp], {o.v}'); return
        s.value32(o, prm.type.cls); s.push('r11d')
    def passreg(s, prm):
        if prm.mode == 'var': s.reference(prm); s.emit(f'mov {prm.reg}, r10d'); return
        o = s.operand(); d = Op('reg', REGS[prm.reg], '', prm.reg)
        if not (o.k == 'reg' and o.v == prm.reg): s.two('mov', d, o)
    # ---- 実行時の条件 ----
    def capture(s, f):                          # 条件の前に要る命令と、条件の綴りを分けて返す
        save, s.out, s.cond_reg = s.out, [], 12
        r = f(); pre, s.out = s.out, save
        return pre, r
    def condition(s):
        s.need('(')
        if s.at('#{'): r = s.capture(s.hybrid)
        else: r = s.capture(s.cond_or)
        s.need(')'); return r
    def hybrid(s):                              # #{ ... }#: true・false へ跳べる命令の列。最後まで来たら true
        s.next(); t, f, e = s.newlab(), s.newlab(), s.newlab()
        save, s.truefalse = s.truefalse, {'true': t, 'false': f}
        while not s.eat('}#'):
            if s.p.k == 'eof': s.err("'}#' がありません")
            s.statement()
        s.truefalse = save
        s.label(t); s.emit('stc', f'jmp {e}'); s.label(f); s.emit('clc'); s.label(e)
        return '@c'
    def cond_or(s):
        r = s.cond_and()
        while s.eat('||'): r = f'{r} || {s.cond_and()}'
        return r
    def cond_and(s):
        r = s.cond_not()
        while s.eat('&&'): r = f'{r} && {s.cond_not()}'
        return r
    def cond_not(s):
        if s.eat('!'):
            return f'!( {s.cond_not()} )'
        if s.at('(') and s.peek().v != 'type':
            s.next(); r = s.cond_or(); s.need(')')
            return f'!( !( {r} ) )'             # 演算子の無い (eax) を、saxx がオペランドと読まないように
        if s.p.k == 'id' and s.p.v[0] == '@' and s.p.v != '@size':
            t = s.next().v
            if t not in FLAGS: s.err(f"'{t}' という条件はありません")
            return t
        a = s.operand()
        if s.at('in') or s.at('not') and s.peek().v == 'in':
            neg = s.next().v == 'not'
            if neg: s.next()
            r = s.within(a); return f'!( {r} )' if neg else f'!( !( {r} ) )'
        rel = s.eat('=', '==', '<>', '!=', '<', '<=', '>', '>=')
        if not rel:
            if a.k == 'imm': return str(a.v)
            if a.k == 'addr': s.err('番地だけの条件は書けません')
            return s.ctext(a, True, a.size)
        b = s.operand()
        if a.k in ('imm', 'addr'): s.err('比較の左には、レジスタかメモリを書きます')
        if a.k == b.k == 'mem': s.err('メモリどうしは比較できません')
        z = s.sized(a, b, '比較')
        if rel[0] in '<>' and rel != '<>' and 'i' in (a.cls, b.cls): rel = 's' + rel
        for m, g in ((a, b), (b, a)):
            if m.k == 'mem' and g.k == 'reg' and g.v in HIGH and not (m.v is None and len(m.regs) == 1 and m.regs[0][0] in ('ebp', 'esp')):
                s.err(f'条件の中では {g.v} とこの形のメモリを比べられません')
        return f'{s.ctext(a, b.k != "reg", z)} {rel} {s.immtext(b, z) if b.k in ("imm", "addr") else s.ctext(b, False, z)}'
    def ctext(s, o, withsize, z):
        if o.k == 'reg': return o.v
        if z not in SIZE: s.err('条件のオペランドの大きさが決まりません')
        if s.cond_reg > 15: s.err('1 つの条件に、メモリのオペランドが多すぎます（4 個まで）')
        a = s.addr(o, f'r{s.cond_reg}')
        if a == f'[r{s.cond_reg}]': s.cond_reg += 1
        return f'{SIZE[z]} {a}' if withsize else a
    def within(s, a):
        if a.k not in ('reg', 'mem') or not a.size: s.err('in の左には、大きさの決まるレジスタかメモリを書きます')
        x, z = s.ctext(a, True, a.size), a.size; sg = 's' if a.cls == 'i' else ''
        def rng(lo, hi):
            if isinstance(lo, bytes) or isinstance(hi, bytes): s.err('範囲には数か文字を書きます')
            if lo > hi: s.err('範囲の下限が上限より大きいです')
            return f'{x} = {s.imm(lo, z)}' if lo == hi else f'( {x} {sg}>= {s.imm(lo, z)} && {x} {sg}<= {s.imm(hi, z)} )'
        if not s.eat('{'):
            lo = s.const(); s.need('..'); return rng(lo, s.const())
        if z != 1: s.err('文字集合と比べられるのは 1 バイトの値です')
        r = []
        while not s.eat('}'):
            if s.p.k == 'str': r += [rng(c, c) for c in s.next().v]
            else: lo = s.const(); r.append(rng(lo, s.const() if s.eat('..') else lo))
            if not s.at('}'): s.need(',')
        return ' || '.join(r) if r else '0'
    # ---- 文 ----
    def splice(s, r): s.out += r[0]; return r[1]
    def semi(s): s.need(';')
    def close(s, *kinds):
        if not s.blocks or s.blocks[-1][0] not in kinds: s.err(f"ここに '{s.t[s.i-1].v}' は書けません")
        return s.blocks.pop()
    def statement(s):
        t = s.p
        if t.k != 'id': 
            if s.eat(';'): return
            s.err(f"文が要ります（'{t.v if not isinstance(t.v, bytes) else '文字列'}' がありました）")
        if s.peek().v == ':' and s.peek().k == 'op':               # ラベル
            s.next(); s.next()
            if t.v in s.cur.labels: s.err(f"ラベル '{t.v}' は 2 度置かれています")
            s.cur.labels[t.v] = 1; s.label(f'h_{s.cur.name}_L_{t.v}'); return
        f = getattr(s, 'st_' + t.v, None) if t.v in STMTS else None
        if f: s.next(); f()
        else: s.instruction(); s.semi()
    def st_if(s):
        c = s.splice(s.condition()); s.need('then'); s.emit(f'if( {c} ) then'); s.blocks.append(['if', 0, s.t[s.i-1].line, 0])
    def st_elseif(s):
        if not s.blocks or s.blocks[-1][0] != 'if' or s.blocks[-1][3]: s.err("ここに 'elseif' は書けません")
        pre, c = s.condition(); s.need('then')
        if pre: s.emit('else'); s.out += pre; s.emit(f'if( {c} ) then'); s.blocks[-1][1] += 1   # 準備の命令は前の条件が偽のときだけ
        else: s.emit(f'elseif( {c} ) then')
    def st_else(s):
        if not s.blocks or s.blocks[-1][0] != 'if' or s.blocks[-1][3]: s.err("ここに 'else' は書けません")
        s.eat(';'); s.blocks[-1][3] = 1; s.emit('else')
    def st_endif(s): b = s.close('if'); s.semi(); s.emit(*['endif;'] * (b[1] + 1))
    def st_while(s):
        pre, c = s.condition(); s.need('do')
        if pre: s.emit('forever'); s.out += pre; s.emit(f'breakif( !( {c} ) );')
        else: s.emit(f'while( {c} ) do')
        s.blocks.append(['while', 'endfor;' if pre else 'endwhile;', s.p.line])
    def st_endwhile(s): b = s.close('while'); s.semi(); s.emit(b[1])
    def st_repeat(s): s.eat(';'); s.emit('repeat'); s.blocks.append(['repeat', 0, s.p.line])
    def st_until(s):
        s.close('repeat'); s.emit('hla_test;'); c = s.splice(s.condition()); s.semi(); s.emit(f'until( {c} );')
    def st_forever(s): s.eat(';'); s.emit('forever'); s.blocks.append(['for', None, s.p.line])
    def st_for(s):
        line = s.p.line; s.need('(')
        if not s.at(';'): s.instruction()
        s.semi(); pre, c = s.capture(s.cond_or); s.semi()
        post, _ = s.capture(lambda: None if s.at(')') else s.instruction()); s.need(')'); s.need('do')
        s.emit('hla_for;'); s.out += pre; s.emit(f'breakif( !( {c} ) );'); s.blocks.append(['for', post, line])
    def st_endfor(s):
        b = s.close('for'); s.semi()
        if b[1] is not None: s.emit('hla_post;'); s.out += b[1]
        s.emit('endfor;')
    def inloop(s):
        if not any(b[0] in ('while', 'repeat', 'for') for b in s.blocks): s.err('ループの外です')
    def st_break(s): s.inloop(); s.semi(); s.emit('break;')
    def st_continue(s): s.inloop(); s.semi(); s.emit('continue;')
    def st_breakif(s): s.inloop(); c = s.splice(s.condition()); s.semi(); s.emit(f'breakif( {c} );')
    def st_continueif(s): s.inloop(); c = s.splice(s.condition()); s.semi(); s.emit(f'continueif( {c} );')
    def st_jt(s, k='jt'):
        c = s.splice(s.condition()); n = s.ident(); s.semi(); s.emit(f'{k}( {c} ) {s.truefalse.get(n) or s.userlabel(n)};')
    def st_jf(s): s.st_jt('jf')
    def st_begin(s): n = s.ident(); s.semi(); s.blocks.append(['begin', n, s.p.line, s.newlab()])
    def st_end(s):
        b = s.close('begin'); n = s.ident(); s.semi()
        if n != b[1]: s.err(f"'end {n}' は 'begin {b[1]}' と合いません")
        s.label(b[3])
    def exitlabel(s):
        n = s.ident(); s.semi()
        for b in reversed(s.blocks):
            if b[0] == 'begin' and b[1] == n: return b[3]
        if n == s.cur.short:
            if 'noframe' in s.cur.opts: s.err('@noframe の手続きからは exit で抜けられません。ret を使います')
            return f'h_{s.cur.name}_exit'
        s.err(f"'{n}' の中ではありません")
    def st_exit(s): s.emit(f'jmp {s.exitlabel()}')
    def st_exitif(s): c = s.splice(s.condition()); s.emit(f'jt( {c} ) {s.exitlabel()};')
    def st_switch(s):                           # hll.hhf の switch。if の連なりに直す
        s.need('('); o = s.operand(); s.need(')'); s.eat(';')
        if o.k != 'reg': s.err('switch にはレジスタを書きます')
        s.blocks.append(['switch', 0, s.p.line, 0, o]); 
        if not s.at('case', 'default', 'endswitch'): s.err('switch の次には case を書きます')
    def st_case(s):
        if not s.blocks or s.blocks[-1][0] != 'switch' or s.blocks[-1][3]: s.err("ここに 'case' は書けません")
        b = s.blocks[-1]; vals = [s.sub(a, s.const) for a in s.args()]; s.eat(';')
        if not vals: s.err('case に値がありません')
        c = ' || '.join(f'{b[4].v} = {s.imm(int(v), b[4].size)}' for v in vals)
        s.emit(f"{'elseif' if b[1] else 'if'}( {c} ) then"); b[1] += 1
    def st_default(s):
        if not s.blocks or s.blocks[-1][0] != 'switch' or s.blocks[-1][3]: s.err("ここに 'default' は書けません")
        b = s.blocks[-1]; s.eat(';'); b[3] = 1
        s.emit('else' if b[1] else 'if( 1 ) then'); b[1] += 1
    def st_endswitch(s): b = s.close('switch'); s.semi(); s.emit(*['endif;'] * (b[1] > 0))
    # ---- 宣言 ----
    def typename(s):
        if s.eat('pointer'): s.need('to'); s.ident(); return Type('pointer', 4, 'p')
        n = s.ident()
        if n not in s.types: s.err(f"'{n}' という型は{'まだ扱えません' if n in UNSUP or n.startswith(('real', 'tbyte', 'cset')) else 'ありません'}")
        return s.types[n]
    def typedecl(s):
        ty, n = s.typename(), 1
        if s.eat('['):
            while True:
                n *= s.const()
                if s.eat(']'): break
                s.need(',')
        return ty, n
    def initval(s, ty):
        if s.eat('['):
            r = []
            while True:
                r += s.initval(ty)
                if s.eat(']'): return r
                s.need(',')
        if s.at('&'): o = s.operand(); return [s.immtext(o, ty.size)]
        v = s.const()
        if s.eat('dup'): s.need('['); r = s.initval(ty); s.need(']'); return r * v
        if isinstance(v, bytes):
            if ty.cls != 's': s.err('文字列は string 型の変数に入れます')
            return [s.strlit(v)]
        if ty.cls == 's' and v: s.err('string 型には文字列を入れます')
        return [str(s.imm(int(v), ty.size))]
    def section(s, kind):
        while s.p.k == 'id' and s.peek().v in (':', ':='):
            n = s.ident()
            if kind in ('const', 'val'):
                ty = None
                if s.eat(':'): ty = s.typename()
                s.need(':='); s.define(n, ('const', s.const())); s.semi(); continue
            s.need(':')
            if kind == 'type':
                ty, k = s.typedecl(); s.semi()
                if k != 1: s.err('配列の型の宣言はまだ扱えません')
                s.types[n] = ty; continue
            ty, k = s.typedecl(); val = None
            if s.eat(':='): val = s.initval(ty)
            if val and len(val) != k: s.err(f"'{n}' は {k} 個ですが、値は {len(val)} 個あります")
            s.semi()
            if kind == 'var':
                if val: s.err('var の変数に初期値は書けません')
                s.cur.locals += ty.size * k; s.define(n, ('local', -s.cur.locals, ty, k, False)); continue
            l = s.asmname(n); s.define(n, ('static', l, ty, k)); s.data.append(l + ':')
            if val: s.data += [f"\t{ {1: '.db', 2: '.dw', 4: '.dd', 8: '.dq'}[ty.size]} {','.join(val[i:i+16])}" for i in range(0, len(val), 16)]
            else: s.data.append(f'\t.zero {ty.size * k}')
    def declarations(s):
        while not s.at('begin'):
            if s.p.k == 'eof': s.err("'begin' がありません")
            k = s.ident()
            if k in ('const', 'val', 'static', 'readonly', 'storage', 'uninitialized', 'var', 'type'):
                if s.p.v == 'end' and s.eat('end'): s.err('空の宣言です')
                s.section(k); 
                if s.at('endstatic', 'endconst', 'endvar', 'endtype', 'endval', 'endreadonly', 'endstorage'): s.next(); s.semi()
            elif k == 'procedure': s.procedure()
            elif k == '#include': s.need('('); f = s.next(); s.need(')'); s.eat(';'); s.include(f)
            elif k in UNSUP or k[0] in '#?': s.err(f"'{k}' はまだ扱えません")
            elif k[0] == '?': s.err('? はまだ扱えません')
            else: s.err(f"宣言が要ります（'{k}' がありました）")
    def include(s, f):
        known = (b'stdlib.hhf', b'stdout.hhf', b'stdio.hhf', b'hll.hhf', b'os.hhf')
        if f.k != 'str' or f.v not in known: s.err('#include できるのは、標準の stdlib.hhf・stdout.hhf・stdio.hhf・hll.hhf・os.hhf だけです')
    def procedure(s):
        n = s.ident(); q = s.cur; old = q.sym.get(n)
        pr = Proc(n if q is s.main else f'{q.name}_{n}', q); pr.short = n; pr.label = 'h_' + pr.name
        if s.eat('('):
            while not s.eat(')'):
                mode = s.eat('val', 'var') or 'val'
                if s.at('valres', 'result', 'name', 'lazy'): s.err(f"'{s.p.v}' の引数はまだ扱えません")
                names = [s.ident()]
                while s.eat(','): names.append(s.ident())
                for x in names: s.reserved(x)
                s.need(':'); ty = None if s.eat('var') else s.typename(); reg = None
                if s.eat('in'):
                    reg = s.ident()
                    if reg not in REGS or REGS[reg] != (4 if mode == 'var' else ty.size): s.err('引数の型とレジスタの大きさが違います')
                if ty and ty.size not in (1, 2, 4) and mode == 'val': s.err('8 バイトの値渡しはまだ扱えません')
                pr.params += [Param(mode, x, ty, reg) for x in names]
                if not s.at(')'): s.need(';')
        s.semi(); fwd = False
        while s.p.k == 'id' and (s.p.v[0] == '@' or s.p.v in ('forward', 'nodisplay', 'noframe')):
            o = s.next().v.lstrip('@')
            if o == 'returns':
                s.need('('); v = s.const(); s.need(')'); pr.returns = v.decode().lower() if isinstance(v, bytes) else None
                if pr.returns not in REGS: s.err('@returns にはレジスタの名前を書きます')
            elif o == 'forward': fwd = True
            elif o in ('nodisplay', 'noalignstack', 'nostackalign', 'noframe', 'frame', 'display', 'alignstack', 'pascal', 'cdecl', 'stdcall', 'leave', 'noleave', 'noenter'): pr.opts.add(o)
            else: s.err(f"'@{o}' はまだ扱えません")
            s.semi()
        if not pr.opts & {'cdecl', 'stdcall'}: pr.opts.add('pascal')
        st = [p for p in pr.params if not p.reg]; off = 8
        for p in (st[::-1] if 'pascal' in pr.opts else st):          # pascal は左から積むので、最後の引数が [ebp+8]
            pr.sym[p.name] = ('local', off, Type('ref', 4, 'p') if p.mode == 'var' else p.type, 1, p.mode == 'var'); off += 4
        pr.parms = off - 8
        for p in pr.params:
            if p.reg: pr.sym[p.name] = ('regparm', p.reg, Type('ref', 4, 'p') if p.mode == 'var' else p.type)
        if len(pr.sym) != len(pr.params): s.err('同じ名前の引数があります')
        if old:
            if old[0] != 'proc' or not old[2].forward: s.err(f"'{n}' は 2 度宣言されています")
            if [x[:1] + x[2:] for x in old[2].params] != [x[:1] + x[2:] for x in pr.params] or old[2].opts != pr.opts and pr.opts - {'pascal'}: s.err(f"'{n}' の形が、先の @forward の宣言と違います")
            old[2].forward = False; pr.opts |= old[2].opts; pr.returns = pr.returns or old[2].returns; s.cur.sym[n] = ('proc', pr.label, pr)
        else: s.define(n, ('proc', pr.label, pr))
        pr.forward = fwd
        if fwd: pr.fline = s.p.line; return
        save, s.blocks, saveout, s.out = s.cur, [], s.out, []
        pr.sym['_parms_'] = ('const', pr.parms); s.cur = pr
        s.declarations(); pr.locals = pr.locals + 3 & ~3; pr.sym['_vars_'] = ('const', pr.locals)
        s.need('begin'); s.endname(n); s.label(pr.label)
        frame = 'noframe' not in pr.opts
        if frame:
            s.push('ebp'); s.emit('mov ebp, esp')
            if pr.locals: s.emit(f'lea rsp, [rsp-{pr.locals}]')
        s.body(n)
        if frame:
            s.label(f'h_{pr.name}_exit'); s.emit('mov esp, ebp'); s.pop('ebp'); s.ret(0 if 'cdecl' in pr.opts else pr.parms)
        s.checklabels(pr); s.procs = getattr(s, 'procs', []) + s.out
        s.cur, s.blocks, s.out = save, [], saveout
    def endname(s, n):
        l = s.p.line; m = s.ident(); s.semi()
        if m != n: s.err(f"'{n}' のはずの所に '{m}' があります", l)
    def body(s, n):
        while not (s.at('end') and not s.blocks):
            if s.p.k == 'eof':
                if s.blocks: s.err(f"ここで始まった {s.blocks[-1][0]} が閉じていません", s.blocks[-1][2])
                s.err(f"'end {n};' がありません")
            s.statement()
        s.need('end'); s.endname(n)
    def checklabels(s, pr):
        for n, l in pr.used:
            if n not in pr.labels: s.err(f"'{n}' というラベルも手続きもありません", l)
        for n, v in pr.sym.items():
            if v[0] == 'proc' and v[2].forward: s.err(f"@forward で宣言した '{n}' の本体がありません", v[2].fline)
    def compile(s):
        while s.eat('#include'): s.need('('); f = s.next(); s.need(')'); s.eat(';'); s.include(f)
        if s.at('unit'): s.err("'unit' はまだ扱えません")
        s.need('program'); n = s.ident(); s.semi()
        s.main = s.cur = Proc(n, None); s.main.short = n
        s.main.sym['nl'] = ('const', b'\n')
        s.declarations(); s.main.locals = s.main.locals + 3 & ~3; s.need('begin'); s.endname(n)
        s.body(n); s.checklabels(s.main)
        head = ['.global _start', '.section .text', '_start:'] + ['\t' + x for x in (
            'mov eax, 9', 'mov edi, 0', 'mov esi, 8388608', 'mov edx, 3', 'mov r10d, 98', 'mov r8, -1', 'mov r9d, 0', 'syscall',   # 4GB より下に 8MB のスタック
            'cmp rax, 0', 'jl _h_nostack', 'lea rsp, [rax+8388592]', 'mov eax, 0', 'mov ebx, 0', 'mov ecx, 0', 'mov edx, 0', 'mov esi, 0', 'mov edi, 0', 'mov ebp, esp')]
        if s.main.locals: head.append(f'\tlea rsp, [rsp-{s.main.locals}]')
        tail = [f'h_{n}_exit:', '\tmov edi, 0', '\tmov eax, 60', '\tsyscall', '_h_nostack:', '\tmov edi, 127', '\tmov eax, 60', '\tsyscall']
        data = s.data + getattr(s, 'strdata', [])
        return '\n'.join(head + s.out + tail + getattr(s, 'procs', []) + (RUNTIME if s.runtime else []) + ['.endsection']
                         + (['.section .data'] + data + ['.endsection'] if data else [])) + '\n'

STMTS = set('if elseif else endif while endwhile repeat until forever for endfor break continue breakif continueif jt jf begin end exit exitif switch case default endswitch'.split())
RUNTIME = '''_h_puts:
	mov r11d, [r10-4]
_h_write:
	pushfq
	push rax
	push rcx
	push rdx
	push rsi
	push rdi
	mov eax, 1
	mov edi, 1
	mov rsi, r10
	mov rdx, r11
	syscall
	pop rdi
	pop rsi
	pop rdx
	pop rcx
	pop rax
	popfq
	ret
_h_putc:
	push r11
	mov r10, rsp
	mov r11d, 1
	call _h_write
	pop r11
	ret
_h_puti:
	mov r13d, 1
	jmp _h_num
_h_putu:
	mov r13d, 0
_h_num:
	mov r12d, 0
	jmp _h_conv
_h_puth:
	mov r13d, 0
_h_conv:
	pushfq
	push rax
	push rcx
	push rdx
	push rbx
	lea rsp, [rsp-32]
	mov eax, r11d
	mov ebx, 0
	cmp r13d, 0
	je _h_abs
	cmp eax, 0
	jge _h_abs
	neg eax
	mov ebx, 1
_h_abs:
	lea r10, [rsp+32]
	mov ecx, 10
	cmp r12d, 0
	je _h_digit
	mov ecx, 16
_h_digit:
	mov edx, 0
	div ecx
	cmp dl, 10
	jb _h_dec
	add dl, 7
_h_dec:
	add dl, 48
	lea r10, [r10-1]
	mov [r10], dl
	cmp ecx, 16
	je _h_hex
	cmp eax, 0
	jne _h_digit
	jmp _h_sign
_h_hex:
	sub r12d, 1
	jne _h_digit
_h_sign:
	cmp ebx, 0
	je _h_out
	lea r10, [r10-1]
	mov BYTE [r10], 45
_h_out:
	lea r11, [rsp+32]
	sub r11, r10
	call _h_write
	lea rsp, [rsp+32]
	pop rbx
	pop rdx
	pop rcx
	pop rax
	popfq
	ret'''.split('\n')

def main():
    a = sys.argv[1:]; ofile = None
    if '-o' in a and a.index('-o') + 1 < len(a): i = a.index('-o'); ofile = a[i+1]; del a[i:i+2]
    if len(a) != 1: print('使い方: hla2sx.py 入力.hla [-o 出力.sx]', file=sys.stderr); return 2
    try: r = Compiler(open(a[0], encoding='utf-8').read()).compile()
    except HlaError as e: print(f'{a[0]}:{e}', file=sys.stderr); return 1
    except OSError as e: print(f'hla2sx: {e}', file=sys.stderr); return 1
    if ofile: open(ofile, 'w', encoding='utf-8').write(r)
    else: sys.stdout.write(r)
    return 0
if __name__ == '__main__': sys.exit(main())
