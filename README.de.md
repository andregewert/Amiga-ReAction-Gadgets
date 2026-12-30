# Amiga ReAction Gadgets

*[English version](README.md)*

Zwei öffentliche ReAction-Gadget-Klassen für **AmigaOS 3.2**, entstanden für den Editor
[TinyDev](https://github.com/andregewert/Amiga-TinyDev) und in jedem anderen Programm verwendbar:

* **dirtree.gadget** zeigt ein Verzeichnis als Baum an (Superklasse `listbrowser.gadget`).
  Verzeichnisse werden erst beim Aufklappen gelesen, die Einträge haben eingebaute Symbole, und
  der Baum folgt Änderungen auf dem Datenträger. Es gibt ein Dateimuster, natürliche Sortierung
  und Hooks für die angezeigten Namen und Farben.
* **minimap.gadget** zeigt den Text eines `texteditor.gadget` verkleinert an und markiert den
  sichtbaren Teil. Es zeichnet in einem eigenen Prozess; Klicken und Ziehen scrollt den Editor.

## Voraussetzungen

* AmigaOS 3.2, ab 68000

## Installation

`Install` aus dem Archiv starten oder die Klassen selbst nach `SYS:Classes/Gadgets/` kopieren. Sie
dürfen auch mit dem eigenen Programm ausgeliefert werden: dann aus dessen Verzeichnis (`PROGDIR:Classes/Gadgets/`) öffnen, wenn sie nicht installiert sind.

## Verwendung

```c
#include <proto/dirtree.h>
#include <gadgets/dirtree.h>

struct Library *DirTreeBase = OpenLibrary("gadgets/dirtree.gadget", 1);

Object *tree = NewObject(DIRTREE_GetClass(), NULL,
    GA_ID, GID_TREE,
    GA_RelVerify, TRUE,
    DIRTREE_Root, "Work:Projekt",
    TAG_END);
```

Die öffentlichen Header [dirtree.h](include/gadgets/dirtree.h) und
[minimap.h](include/gadgets/minimap.h) sind die vollständige Referenz (englisch), mit allen
Attributen und den Aufrufen, die die Ereignisschleife der Anwendung machen muss. [GadgetDemo.c](demo/GadgetDemo.c) ist ein
vollständiges Beispiel, ein kleiner Dateibetrachter mit beiden Klassen; im Archiv liegt es fertig
übersetzt bei.

## Bauen

Benötigt [bebbos amiga-gcc](https://github.com/bebbo/amiga-gcc) mit NDK 3.2 in `/opt/amiga` (sonst
`make PREFIX=...`).

```
git clone --recursive https://github.com/andregewert/Amiga-ReAction-Gadgets.git
make                 # bin/dirtree.gadget, bin/minimap.gadget, bin/GadgetDemo
make check           # Host-Tests
make guide-dirtree   # Referenz als AmigaGuide (benötigt Doxygen), ebenso guide-minimap
make dist            # Aminet-Archiv dist/ReActionGadgets.lha (benötigt Doxygen)
```

## Icons

Die **Masonicons** im Archiv hat **Martin "Mason" Merz** gestaltet
([masonicons.info](http://www.masonicons.info/)). Vielen Dank dafür! Sie werden mit seiner
freundlichen Genehmigung benutzt und stehen nicht unter der MIT-Lizenz.

## Autor

**André Gewert**  
Elisenstraße 4  
23554 Lübeck  
[agewert@ubergeek.de](mailto:agewert@ubergeek.de) · [www.ubergeek.de](https://www.ubergeek.de)

Wer sich bedanken oder mich unterstützen möchte, schickt mir gern eine Postkarte an die Adresse
oben.

Der größte Teil des Codes wurde mit [Claude Code](https://claude.com/claude-code) (Anthropic)
geschrieben. Konzept, Entscheidungen und Tests auf dem Amiga: André Gewert.

## Lizenz

MIT, siehe [LICENSE](LICENSE).
