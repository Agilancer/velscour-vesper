#!/usr/bin/env python3
"""tests/comments.py: a `//` comment set in the middle of one of our long lines takes the code after it along, without a word from the compiler. This finds them: a comment that ends like code does."""
import glob, re, sys
bad = 0
for f in sorted(glob.glob('src/**/*.[ch]', recursive=True) + glob.glob('games/**/*.[ch]', recursive=True) + glob.glob('games/**/*.js', recursive=True) + glob.glob('tests/*.c') + glob.glob('tests/*.mjs')):
    for n, l in enumerate(open(f, encoding='utf-8'), 1):
        bare = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|`(?:\\.|[^`\\])*`|(?<=[(,=:\[!&|?{};] )/(?!/)(?:\\.|\[[^\]]*\]|[^/\\\n])+/', lambda m: '_' * len(m[0]), l); k = re.search(r'(?<![:\w])//', bare)
        if k and l[:k.start()].strip() and re.search(r'[;{}]\s*$', bare[k.start():]) and re.search(r'\)\s+(?:if|for|while|return|const|let|static|char|int|bool)\b|\)[^()]*;\s*\w+[\w.\->\[\]]*(?:\(| =)', bare[k.start():]): bad += 1; print(f'FAULT {f}:{n}: code after a comment: {l[k.start():].strip()[:150]}')
print(f'{bad} faults'); sys.exit(bad > 0)
