#!/usr/bin/env python3
"""Compiles the rules on this computer and runs them beside the original's code, with the same keys.

    compare.py [SEEDS [PASSES]]     8 seeds of 6000 passes, for each level and two ways to play

The whole state must be the same after each pass: hero, glove, things, score, scroll and sound.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
OUT = os.path.join(TOP, 'build', 'test')


def main():
    seeds = int(sys.argv[1]) if len(sys.argv) > 1 else 8
    passes = sys.argv[2] if len(sys.argv) > 2 else '6000'
    tape = os.path.join(TOP, 'original', 'SCOS_DOO.TAP')
    if not os.path.exists(tape):
        sys.exit('original/SCOS_DOO.TAP is missing')
    os.makedirs(OUT, exist_ok=True)
    program = os.path.join(OUT, 'compare')
    here = os.path.join(TOP, 'test', 'rules')
    rules = os.path.join(TOP, 'src', 'rules')
    subprocess.run(['cc', '-O2', '-w', '-DRULES_HOST', '-o', program, os.path.join(here, 'compare.c'),
                    os.path.join(rules, 'rules.c'), os.path.join(rules, 'state.c')], check=True)
    cases = [(str(s + 1), passes, str(level), str(mode)) for level in range(4) for mode in (1, 2) for s in range(seeds)]
    with ThreadPoolExecutor(4) as pool:
        done = list(pool.map(lambda c: subprocess.run([program, tape, *c], capture_output=True, text=True), cases))
    bad = [(c, r) for c, r in zip(cases, done) if r.returncode]
    for c, r in bad[:4]:
        print('seed %s passes %s level %s mode %s\n%s%s' % (*c, r.stdout[:1500], r.stderr[:300]))
    print('%d of %d cases are the same' % (len(cases) - len(bad), len(cases)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
