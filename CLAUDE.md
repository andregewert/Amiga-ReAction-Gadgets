# Amiga ReAction Gadgets – Hinweise für Claude

`dirtree.gadget` und `minimap.gadget`: ReAction-Klassen für AmigaOS 3.2, aus TinyDev
(`~/Dokumente/TinyDev`) mit ihrer Git-Historie herausgelöst. Beschreibung für Anwender:
`README.md` und `README.de.md` (gleicher Inhalt).

Gemeinsame Regeln aller Amiga-Projekte (Submodule `amiga-devkit/`, gepinnt auf ein Tag):

@amiga-devkit/docs/Amiga-Regeln.md
@amiga-devkit/docs/Dokumentation.md

## Aufbau

| Pfad | Inhalt |
|---|---|
| `src/common/` | Library-Rahmen aller Klassen, je Klasse mit deren `class_config.h` übersetzt und zuerst gelinkt |
| `src/dirtree/` | `dirtree_class.c` (Klasse), `dirtree_icons.c` (private Image-Klasse der Symbole), `dirtree_sort.c` (portable natürliche Sortierung) |
| `src/minimap/` | `minimap_class.c`, Klasse mit eigenem Zeichenprozess |
| `include/gadgets/` | öffentliche Header, zugleich die Referenz |
| `sfd/` | Schnittstellen; `make headers` erzeugt daraus `include/proto`, `inline`, `clib` (eingecheckt, nicht von Hand ändern) |
| `demo/` | `GadgetDemo.c`, Beispielprogramm mit beiden Klassen (nur englisch, ohne Katalog, bewusst kurz); zeigt die Aufrufe, die ein Header verlangt, und zieht bei Änderungen daran mit |
| `tests/` | Host-Tests (`make check`) |
| `package/`, `tools/mkdist.py` | Aminet-Paket `ReActionGadgets` (`make dist`): Installer, Readme, Klassen, Entwickler-Dateien |
| `icons/Masonicons/` | fertige Icons von Martin "Mason" Merz, Bilder nicht ändern; die übrigen Sätze erzeugt `make icons` |

## Regeln

- **Allgemein halten:** kein Code und keine Header einer bestimmten Anwendung.
- **Kein DOS in der Eingabeverarbeitung** (GM_HANDLEINPUT, Notifications): Die Klasse meldet nur,
  die Anwendung stößt die Arbeit aus ihrem Prozess an.
- **C-Laufzeit:** nur der Library-Rahmen und die String-Funktionen von libnix, kein stdio.
- **Neuzeichnen:** Eine Subklasse eines ReAction-Gadgets zeichnet sich nach OM_SET/OM_UPDATE
  selbst neu, wenn die Superklasse einen Wert ungleich 0 liefert (diese zeichnet nur Objekte
  ihrer eigenen Klasse).
- **dirtree.gadget** liest nur geöffnete Verzeichnisse und bleibt begrenzt (Vorgabe: 16 Ebenen,
  2048 Einträge).
- **minimap.gadget** hat höchstens einen Auftrag gleichzeitig, zeichnet nur mit einer Größe und
  beendet seinen Prozess in OM_DISPOSE.
- **CPU:** 68000 (`-m68000 -msoft-float`), abweichend von der Devkit-Vorgabe.
- **Versionen** (`class_config.h`, `$VER` der Header und `.sfd`) nur zu einem Release und auf Ansage.
- **Vor einem Commit:** `make`, `make check`, bei geänderten Kommentaren oder Schnittstellen
  `make docs docs-dirtree docs-minimap`.
- **Als Submodul:** Ein Projekt ruft `make -C <Pfad> B=... O=... DEVKIT=... classes` mit absoluten
  Pfaden auf. Diese Variablen und das Ziel `classes` erhalten.
