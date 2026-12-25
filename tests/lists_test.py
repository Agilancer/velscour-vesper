#!/usr/bin/env python3
"""tests/lists_test.py: games/page/lists.c, which has lists taken apart by place: a script full of traps says the same before and after, what is no pattern stays, and what cannot be read is given back untouched. Needs a C compiler and JavaScriptCore, as `make` does. Seconds."""
import pathlib, subprocess, sys, tempfile
ROOT = pathlib.Path(__file__).resolve().parent.parent; bad = 0
def ok(what, cond, extra=''):
    global bad; print(('ok    ' if cond else 'FAULT ') + what + (f'   {extra}' if extra != '' and not cond else '')); bad += not cond
C = r'''
#include "../games/page/page.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
void vlog(const char *f, ...) { (void)f; }
static char said[1 << 16]; static size_t ns;
static JSValueRef P(JSContextRef c, JSObjectRef f, JSObjectRef t, size_t n, const JSValueRef a[], JSValueRef *e) { (void)f; (void)t; (void)e; for (size_t i = 0; i < n; i++) { JSStringRef s = JSValueToStringCopy(c, a[i], NULL); ns += JSStringGetUTF8CString(s, said + ns, sizeof said - ns - 4) - 1; said[ns++] = i + 1 < n ? ' ' : '\n'; JSStringRelease(s); } return JSValueMakeUndefined(c); }
static void run(const char *t) { JSGlobalContextRef c = JSGlobalContextCreate(NULL); JSStringRef n = JSStringCreateWithUTF8CString("say"), s = JSStringCreateWithUTF8CString(t); ns = 0; JSObjectSetProperty(c, JSContextGetGlobalObject(c), n, JSObjectMakeFunctionWithCallback(c, n, P), 0, NULL); JSValueRef e = NULL; JSEvaluateScript(c, s, NULL, NULL, 1, &e); if (e) { JSStringRef m = JSValueToStringCopy(c, e, NULL); ns += JSStringGetUTF8CString(m, said + ns, 900) - 1; } said[ns] = 0; }
int main(int argc, char **v) { FILE *f = fopen(v[1], "rb"); static char b[1 << 16]; if (!f || argc < 2) return 9; b[fread(b, 1, sizeof b - 1, f)] = 0; int n = 0; char *o = lists_plain(b, &n); if (!o) { puts("untouched"); return 0; } run(b); char *one = strdup(said); run(o); printf("%d %s\n%s", n, strcmp(one, said) ? "OTHERWISE" : "same", o); fprintf(stderr, "%s---\n%s", one, said); return 0; }
'''
T = pathlib.Path(tempfile.mkdtemp(prefix='vesper-lists-')); (T / 'tests').mkdir(); c = T / 'tests/t.c'; c.write_text(C.replace('../games', str(ROOT / 'games')).replace('#include <stdlib.h>', '#include <stdlib.h>\n#include <string.h>')); flags = subprocess.run(['pkg-config', '--cflags', '--libs', 'javascriptcoregtk-4.1'], capture_output=True, text=True).stdout.split()
r = subprocess.run(['cc', '-O1', '-D_GNU_SOURCE', str(c), str(ROOT / 'games/page/lists.c'), '-o', str(T / 't'), *flags], capture_output=True, text=True); ok('it is built', not r.returncode, r.stderr[:900])
def take(js): (T / 's.js').write_text(js); return subprocess.run([str(T / 't'), str(T / 's.js')], capture_output=True, text=True)
for what, n, js in (
    ('a let, a hole, a value to fall back on', 2, "let [a, b, c = 3] = [1, 2]; const [d, , e] = [4, 5, 6]; say(a, b, c, d, e);"),
    ("a function's parameters, of every sort", 6, "function g([x, y], z) { return x / y / z; } const o = { m([a, b]) { return a * b; } }, k = ([a, b] = [1, 2]) => a + b, h = (x, [p, q = 'a,]', , r], t) => p + q + r + t; say(g([8, 2], 2), o.m([3, 4]), k(), h(0, [1, undefined, 9, 4], 5)); class Q { static s([a, b]) { return b; } } say(Q.s([1, 2]), [[1, 2]].map(([a, b]) => b));"),
    ('lists in lists, walked over', 1, "for (const [k, [m, n]] of [[1, [2, 3]]]) say(k, m, n);"),
    ('what comes from an iterator is left', 0, "const s = new Set([7, 8]); let [u, v] = s.values(), w = 0; let [m, n] = new Map([[1, 2], [3, 4]]); say(u, v, m, n);"),
    ('a rest is left', 0, "let [d, ...e] = [1, 2, 3]; say(d, e);"),
    ('a list that is no pattern is left', 0, "let a = 1, b = 2; let z = [a, b]; if ([a, b]) say('yes'); say([a, b].length, z); [a, b] = [b, a]; say(a, b); const f = (l) => l.length; if (f([a, b])) { say(f([a, b], 1)); } switch (f([a, b])) { case 2: say('two'); }"),
    ('texts, templates and expressions of signs', 1, "say('[a, b] =', /[/\\]]let [a, b] =/.test('/'), `let [a, b] = ${((h) => { let [i, j] = h; return `${i}-${j}`; })('xy')}`); /* let [a, b] = 1 */ // let [a, b] = 2\nsay(4 / 2 / 1);"),
    ('nothing to take apart says so in the same words', 2, "try { (([a, b]) => a)(null); } catch (e) { say('threw'); } let l = undefined; try { let [a, b] = l; } catch (e) { say('threw'); }")):
    p = take(js); w = p.stdout.split(None, 2); ok(what, w[:2] == [str(n), 'same'] and 'Error' not in p.stderr, p.stdout + p.stderr)
ok('what is not whole is given back untouched', take("let [a, b] = [1, 2); say(a);").stdout == 'untouched\n' and take("say('no end").stdout == 'untouched\n')
p = take("const f = (l) => { let q = 0; for (let i = 0; i < 48; i++) q += l[0] * i; return q; }; function rain(g, [x0, x1, out, lean = 0.16, heavy], t) { let q = out ? 1 : 0; for (let i = 0; i < 48; i++) q += f([x0, x1]) * lean + t; return heavy ? q * 1.5 : q; } let q = 0; for (let i = 0; i < 4000; i++) q += rain(0, [1, 2], 3); for (let i = 0; i < 400; i++) q += rain(0, [1, 2, 1], 3); say(q > 0);"); ok('made fast with two and then given three', 'OTHERWISE' not in p.stdout and p.stderr.endswith('true\n'), p.stderr)
subprocess.run(['rm', '-rf', str(T)]); print(f'{bad} faults'); sys.exit(bad > 0)
