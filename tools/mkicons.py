#!/usr/bin/env python3
# mkicons.py - Workbench icons of the ReActionGadgets distribution
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# The icon writer (classic 4 colour icons, Modern Icons, NewIcons) and the
# motifs drawer, readme, license, install and tiles come from
# amiga-devkit/tools/amigaicons.py (git submodule). This file adds the motif
# gadgetdemo: a window with a tree on the left, the lines of a text and its
# minimap on the right.
#
# Run directly (or "make icons") to write sample icons of all styles to
# icons/<Style>/ and a preview picture icons/preview.png.

import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'amiga-devkit', 'tools'))
import amigaicons as ai  # noqa: E402

from amigaicons import WBDRAWER, WBTOOL, WBPROJECT  # noqa: E402,F401

MULTIVIEW = 'SYS:Utilities/MultiView'
WHITE, TEXT, BLUE, GREY, PAPER, GREEN = ai.WHITE, ai.TEXT, ai.BLUE, ai.GREY, ai.PAPER, ai.GREEN


def pic_demo():
    c = ai.Canvas(40, 24)
    c.rect(1, 1, 38, 22, 2)
    c.frame(1, 1, 38, 22, 1, 1)
    c.rect(2, 2, 37, 4, 3)                                  # title bar
    c.rect(4, 7, 4, 19, 1)                                  # the tree
    for y in (7, 11, 15, 19):
        c.rect(5, y, 10, y, 1)
    c.rect(13, 5, 13, 21, 1)
    for y, x1 in ((8, 26), (11, 22), (14, 27), (17, 20)):   # the text
        c.rect(16, y, x1, y, 1)
    c.rect(30, 5, 30, 21, 1)
    c.rect(32, 7, 36, 12, 3)                                # the visible part
    for y in (14, 16, 18):
        c.rect(32, y, 35, y, 1)
    return c


def m_demo(s, c):
    c.rect(2, 4, 39, 34, s.line(GREY[1]))
    c.rect(3, 5, 38, 8, s.ramp(*BLUE)(3, 5, 38, 8))
    c.rect(4, 6, 6, 7, WHITE)
    c.rect(3, 9, 38, 33, s.ramp(WHITE, PAPER[1])(3, 9, 38, 33))
    c.line(14, 9, 14, 33, GREY[1])
    c.line(30, 9, 30, 33, GREY[1])
    c.line(5, 12, 5, 28, GREY[1])                           # the tree
    for y in (12, 17, 22, 27):
        c.rect(6, y, 7, y + 1, BLUE[1])
        c.line(9, y, 12, y, TEXT)
    for y, x1, p in ((12, 27, GREEN[1]), (15, 24, GREEN[1]), (19, 26, TEXT), (22, 22, TEXT),
                     (25, 27, TEXT), (28, 20, TEXT)):       # the text
        c.line(17, y, x1, y, p)
    c.rect(32, 11, 37, 18, BLUE[0])                         # the visible part
    for y, x1, p in ((12, 36, GREEN[1]), (14, 35, GREEN[1]), (16, 36, TEXT), (20, 34, TEXT), (22, 36, TEXT),
                     (24, 35, TEXT), (26, 36, TEXT), (28, 33, TEXT)):
        c.line(33, y, x1, y, p)


def n_demo(c, sel):
    """ selected: the visible part has moved on in the minimap """
    def panes(c, box, u0, u1, t0, t1, sel):
        def row(t, a, b, p):
            for u in range(a, b + 1):
                c.put(box.x0 + u, box.ymid(u) + t, p)
        top = t0 + (6 if sel else 1)
        for t in range(top, top + 5):
            row(t, u1 - 3, u1, ai.N_LBLUE)
        for i, t in enumerate(range(t0 + 2, t1, 2)):
            row(t, u0, u0 + (1 if i % 2 else 2), ai.N_YELLOW)
            row(t, u0 + 5, u0 + 5 + (3, 2, 4, 1, 3, 2, 4)[i % 7], WHITE)
            row(t, u1 - 2, u1 - (i % 2), WHITE)
    ai.n_monitor(c, panes, sel)


ai.register('gadgetdemo', pic_demo, m_demo, n_demo)

ROLES = ('drawer', 'gadgetdemo', 'readme', 'license', 'install')
SAMPLES = (('Drawer', 'drawer', WBDRAWER, {}),
           ('GadgetDemo', 'gadgetdemo', WBTOOL, {'stack': 32768}),
           ('ReadMe', 'readme', WBPROJECT, {'default_tool': MULTIVIEW}),
           ('License', 'license', WBPROJECT, {'default_tool': MULTIVIEW}),
           ('Install', 'install', WBPROJECT, {'default_tool': 'Installer'}))


if __name__ == '__main__':
    ai.write_samples(os.path.join(ROOT, 'icons'), SAMPLES, ROLES)
