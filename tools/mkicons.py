#!/usr/bin/env python3
# mkicons.py - Workbench icons of the ReActionGadgets distribution
#
# Copyright (c) 2026 André Gewert <agewert@ubergeek.de>, MIT License
#
# The icon writer (classic 4 colour icons, Modern Icons, NewIcons) and all
# motifs used here come from amiga-devkit/tools/amigaicons.py (git submodule).
#
# Run directly (or "make icons") to write sample icons of all styles to
# icons/<Style>/ and a preview picture icons/preview.png.

import os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'amiga-devkit', 'tools'))
import amigaicons as ai  # noqa: E402

from amigaicons import WBDRAWER, WBPROJECT  # noqa: E402,F401

MULTIVIEW = 'SYS:Utilities/MultiView'
ROLES = ('drawer', 'readme', 'license', 'install')
SAMPLES = (('Drawer', 'drawer', WBDRAWER, {}),
           ('ReadMe', 'readme', WBPROJECT, {'default_tool': MULTIVIEW}),
           ('License', 'license', WBPROJECT, {'default_tool': MULTIVIEW}),
           ('Install', 'install', WBPROJECT, {'default_tool': 'Installer'}))


if __name__ == '__main__':
    ai.write_samples(os.path.join(ROOT, 'icons'), SAMPLES, ROLES)
