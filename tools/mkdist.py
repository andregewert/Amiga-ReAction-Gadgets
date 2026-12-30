#!/usr/bin/env python3
# mkdist.py - builds the Aminet archive ReActionGadgets.lha from the built tree
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# Creates dist/ReActionGadgets/ with the installer script, the classes, the
# example program with its source, the developer files (includes, SFD, references as AmigaGuide) and the icons (the
# Masonicons of icons/Masonicons/ next to the files, every style in Icons/),
# then packs it. The sources are not in the archive, the readme names the
# repository. Run "make dist".

import os, shutil, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mkicons import ROOT, MULTIVIEW, WBDRAWER, WBTOOL, WBPROJECT  # noqa: E402  (registers the motif)
from distlib import copy, copytree, package_icons, pack  # noqa: E402

NAME = 'ReActionGadgets'
CLASSES = ('dirtree', 'minimap')
DIST = os.path.join(ROOT, 'dist')
PKG = os.path.join(DIST, NAME)


def main():
    def b(*p):
        return os.path.join(ROOT, *p)
    shutil.rmtree(DIST, ignore_errors=True)
    os.makedirs(PKG)

    copy(b('package', NAME + '.readme'), os.path.join(PKG, NAME + '.readme'))
    copy(b('package', 'Install'), os.path.join(PKG, 'Install'))
    copy(b('LICENSE'), os.path.join(PKG, 'LICENSE'))
    dev = os.path.join(PKG, 'Developer')
    for sub in ('gadgets', 'proto', 'inline', 'clib'):
        copytree(b('include', sub), os.path.join(dev, 'Include', sub))
    copytree(b('sfd'), os.path.join(dev, 'SFD'))

    copy(b('bin', 'GadgetDemo'), os.path.join(PKG, 'Demo', 'GadgetDemo'))
    copy(b('demo', 'GadgetDemo.c'), os.path.join(PKG, 'Demo', 'GadgetDemo.c'))

    icons = [('Install', 'install', WBPROJECT,
              dict(default_tool='Installer', tooltypes=('APPNAME=' + NAME, 'MINUSER=AVERAGE'))),
             (NAME + '.readme', 'readme', WBPROJECT, dict(default_tool=MULTIVIEW)),
             ('Demo/GadgetDemo', 'gadgetdemo', WBTOOL, dict(stack=32768)),
             ('Demo/GadgetDemo.c', 'readme', WBPROJECT, dict(default_tool=MULTIVIEW)),
             ('LICENSE', 'license', WBPROJECT, dict(default_tool=MULTIVIEW))]
    for c in CLASSES:
        copy(b('bin', c + '.gadget'), os.path.join(PKG, 'Classes', 'Gadgets', c + '.gadget'))
        guide = c + '.gadget.guide'
        copy(b('build', c + '.guide'), os.path.join(dev, guide))
        icons.append(('Developer/' + guide, 'readme', WBPROJECT, dict(default_tool=MULTIVIEW)))
    icons += [(d, 'drawer', WBDRAWER, {})
              for d in ('Classes', 'Classes/Gadgets', 'Demo', 'Developer', 'Developer/Include', 'Developer/SFD', 'Icons')]

    top = b('icons', 'Masonicons')
    have = {os.path.relpath(os.path.join(d, f), top)[:-5]
            for d, _, files in os.walk(top) for f in files if f.endswith('.info')}
    want = {i[0] for i in icons} | {NAME, 'AUTHOR'}
    if have != want:
        print('warning: Masonicons missing:', sorted(want - have), 'left over:', sorted(have - want))
    package_icons(PKG, NAME, icons)
    pack(DIST, NAME)


if __name__ == '__main__':
    main()
