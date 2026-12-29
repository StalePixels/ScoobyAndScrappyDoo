#!/usr/bin/env python3
"""Runs the program on the emulated Next from NextZXOS, with a Lua probe.

    next.py PROBE [SECONDS] [key=value ...]

Variables of the shell: SCOOBY_HARNESS, the folder of pinesy-harness;
SCOOBY_BUILD, debug or release (release). The original is in original/.
The pairs go to the probe in its table `opt`. tape=none leaves the original out. The run's folder is build/test/runs/PROBE/...
"""
import os
import shutil
import subprocess
import sys

TOP = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))


def symbols(build):
    out = {}
    for line in open(os.path.join(TOP, 'build', build, 'tmp', 'ScoobyAndScrappyDoo.map')):
        part = line.split()
        if len(part) > 3 and part[1] == '=' and part[2][0] == '$':
            name = part[0]          # a static name has its file in front: people_c__sprites
            name = name[1:] if name[0] == '_' else name.replace('_c__', '.', 1)
            out[name] = int(part[2][1:], 16)
    return out


def main():
    harness = os.environ.get('SCOOBY_HARNESS')
    if not harness:
        sys.exit('SCOOBY_HARNESS is missing: the folder of pinesy-harness')
    build = os.environ.get('SCOOBY_BUILD', 'release')
    name = sys.argv[1]
    seconds = sys.argv[2] if len(sys.argv) > 2 else '40'
    tag = name + ''.join('-' + a.replace('=', '').replace(',', '_').replace(':', '').replace('/', '') for a in sys.argv[3:])
    work = os.path.join(TOP, 'build', 'test', 'work', tag)
    os.makedirs(work, exist_ok=True)
    tape = os.path.join(work, 'SCOS_DOO.TAP')
    shutil.copy(os.path.join(TOP, 'original', 'SCOS_DOO.TAP'), tape)
    with open(os.path.join(work, 'probe.lua'), 'w') as f:
        f.write('local pinesy = ...\nlocal sym = {\n')
        f.writelines(' ["%s"] = 0x%X,\n' % s for s in symbols(build).items())
        f.write('}\nlocal opt = {%s}\nlocal out = "%s/"\n' % (', '.join('%s = "%s"' % tuple(a.split('=')) for a in sys.argv[3:]), work))
        f.write(open(os.path.join(TOP, 'test', 'next', 'common.lua')).read())
        f.write(open(os.path.join(TOP, 'test', 'next', name + '.lua')).read())
    scn = os.path.join(work, tag + '.scn')
    with open(scn, 'w') as f:
        f.write('put %s/build/%s/ScoobyAndScrappyDoo.nex /scooby/ScoobyAndScrappyDoo.nex\n' % (TOP, build))
        if 'tape=none' in sys.argv:             # the program downloads it
            f.write('autostart .cd "/scooby"\n')
        else:
            f.write('put %s /scooby/SCOS_DOO.TAP\nno-network\nmame -nothrottle\n' % tape)
            f.write('autostart .cd "/scooby"\n')
        f.write('autostart .nexload ScoobyAndScrappyDoo.nex\nseconds %s\n' % seconds)
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(work, 'probe.lua'),
               PINESY_HARNESS_RUNS=os.path.join(TOP, 'build', 'test', 'runs'))
    env.setdefault('PINESY_HARNESS_IMAGES', os.path.join(TOP, 'build', 'test', 'images'))
    r = subprocess.run([os.path.join(harness, 'run.py'), scn], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    run = [l.split(None, 2)[2] for l in r.stdout.split('\n') if l.startswith('run dir')]
    if run:
        shutil.copy(os.path.join(run[0], 'mame.log'), os.path.join(work, 'mame.log'))
        for l in open(os.path.join(run[0], 'mame.log')):
            if l.startswith('probe:'):
                print(l.rstrip())
        print('run', run[0])
    else:
        print(r.stdout)
    return r.returncode


if __name__ == '__main__':
    sys.exit(main())
