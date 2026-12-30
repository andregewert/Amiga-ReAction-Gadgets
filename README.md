# Amiga ReAction Gadgets

*[Deutsche Fassung](README.de.md)*

Two public ReAction gadget classes for **AmigaOS 3.2**, made for the editor
[TinyDev](https://github.com/andregewert/Amiga-TinyDev) and usable in any other program:

* **dirtree.gadget** shows a directory as a tree (superclass `listbrowser.gadget`). Directories
  are read when they are opened, entries have built-in symbols, and the tree follows changes on
  disk. A file pattern, natural sorting and hooks for the shown names and colours are available.
* **minimap.gadget** shows a scaled overview of the text of a `texteditor.gadget` with the visible
  part marked. It renders in a process of its own; clicking and dragging scrolls the editor.

## Requirements

* AmigaOS 3.2, 68000 and up

## Installation

Start `Install` from the archive, or copy the classes to `SYS:Classes/Gadgets/` yourself. You may
also deliver them with your program and open them from its own drawer (`PROGDIR:Classes/Gadgets/`) if they are not installed.

## Usage

```c
#include <proto/dirtree.h>
#include <gadgets/dirtree.h>

struct Library *DirTreeBase = OpenLibrary("gadgets/dirtree.gadget", 1);

Object *tree = NewObject(DIRTREE_GetClass(), NULL,
    GA_ID, GID_TREE,
    GA_RelVerify, TRUE,
    DIRTREE_Root, "Work:Project",
    TAG_END);
```

The public headers [dirtree.h](include/gadgets/dirtree.h) and
[minimap.h](include/gadgets/minimap.h) are the complete reference, with all attributes and the
calls the application's event loop has to make. [GadgetDemo.c](demo/GadgetDemo.c) is a complete
example, a small file viewer with both classes; the archive contains it ready to run.

## Building

Needs [bebbo's amiga-gcc](https://github.com/bebbo/amiga-gcc) with NDK 3.2 in `/opt/amiga` (or
`make PREFIX=...`).

```
git clone --recursive https://github.com/andregewert/Amiga-ReAction-Gadgets.git
make                 # bin/dirtree.gadget, bin/minimap.gadget, bin/GadgetDemo
make check           # host tests
make guide-dirtree   # reference as AmigaGuide (needs Doxygen), also guide-minimap
make dist            # Aminet archive dist/ReActionGadgets.lha (needs Doxygen)
```

## Icons

The **Masonicons** in the archive were made by **Martin "Mason" Merz**
([masonicons.info](http://www.masonicons.info/)). Many thanks for them! They are used with his kind
permission and are not covered by the MIT License.

## Author

**André Gewert**  
Elisenstraße 4  
23554 Lübeck, Germany  
[agewert@ubergeek.de](mailto:agewert@ubergeek.de) · [www.ubergeek.de](https://www.ubergeek.de)

If you like this software and want to say thank you or support me, please send a postcard
to the address above.

Most of the code was written with [Claude Code](https://claude.com/claude-code) (Anthropic).
Concept, decisions and tests on the Amiga: André Gewert.

## License

MIT, see [LICENSE](LICENSE).
