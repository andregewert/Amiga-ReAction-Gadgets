/**
 * @file GadgetDemo.c
 * @brief GadgetDemo, a small file viewer with dirtree.gadget and
 *        minimap.gadget.
 *
 * @verbatim
   GadgetDemo [DRAWER] <drawer>
   @endverbatim
 *
 * A drawer as a tree on the left; a double-click on a file shows it in the
 * texteditor.gadget in the middle, with the minimap on the right. The text
 * can be edited to see the minimap follow, but it is never saved. From the
 * Workbench a drawer may be passed with a shift-click. Without a drawer the
 * one above the program is shown.
 *
 * What the example shows:
 * - opening the classes, installed or delivered with the program
 *   (open_class()),
 * - the work the application does for them in its event loop (event_loop()):
 *   DIRTREE_HandleEvent after a GADGETUP, DIRTREE_Refresh when a shown
 *   drawer changed, MINIMAP_Update after every batch of events,
 * - scrolling the editor from the minimap (idcmp_entry(), scroll_editor()),
 *   beside the usual scrollers (struct Bar),
 * - hooks for the colours of the tree's entries (tree_pen()) and of the
 *   minimap's lines (minimap_line()),
 * - the order in which to clean up (close_window()).
 *
 * The hooks go through HookEntry() of amiga.lib and need no register
 * arguments. Only __stack, __stdiowin and _WBenchMsg belong to the C
 * library used here (libnix).
 *
 * Copyright (c) 2026 André Gewert <agewert@ubergeek.de>
 * Released under the MIT License, see LICENSE.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <graphics/view.h>
#include <utility/hooks.h>
#include <intuition/intuition.h>
#include <intuition/icclass.h>
#include <intuition/gadgetclass.h>
#include <libraries/asl.h>
#include <libraries/gadtools.h>
#include <workbench/startup.h>
#include <classes/window.h>
#include <gadgets/button.h>
#include <gadgets/layout.h>
#include <gadgets/listbrowser.h>
#include <gadgets/scroller.h>
#include <gadgets/texteditor.h>
#include <gadgets/dirtree.h>
#include <gadgets/minimap.h>

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/asl.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/window.h>
#include <proto/button.h>
#include <proto/layout.h>
#include <proto/listbrowser.h>
#include <proto/scroller.h>
#include <proto/texteditor.h>
#include <proto/dirtree.h>
#include <proto/minimap.h>
#include <clib/alib_protos.h>

#include <string.h>

/** The version string. */
static const char version[] __attribute__((used)) = "$VER: GadgetDemo 1.0 (15.11.2026)";

/** libnix swaps to a stack of this size (linked with -Wl,-u,___stkinit):
 *  the 4 KB of many icons are too little for ReAction. */
unsigned long __stack = 32768;

/** Started from the Workbench, libnix must not open a console window. */
char *__stdiowin = NULL;
extern struct WBStartup *_WBenchMsg;    /**< the Workbench message, NULL from the Shell (libnix) */

/* The bases are initialised explicitly: as COMMON symbols they would pull in
 * the auto-open stubs of libstubs.a. */
struct Library *AslBase = NULL;         /**< asl.library */
struct Library *WindowBase = NULL;      /**< window.class */
struct Library *ButtonBase = NULL;      /**< button.gadget */
struct Library *LayoutBase = NULL;      /**< layout.gadget */
struct Library *ListBrowserBase = NULL; /**< listbrowser.gadget, the superclass of dirtree.gadget */
struct Library *ScrollerBase = NULL;    /**< scroller.gadget */
struct Library *TextFieldBase = NULL;   /**< texteditor.gadget */
struct Library *DirTreeBase = NULL;     /**< dirtree.gadget */
struct Library *MinimapBase = NULL;     /**< minimap.gadget */

#define PATH_SIZE 512                   /**< size of the buffers for paths */
#define MAX_FILE  (512 * 1024)          /**< bigger files are not shown */

/** Gadget IDs. */
enum {
    GID_TREE = 1,                       /**< the directory tree */
    GID_EDITOR,                         /**< the text */
    GID_MINIMAP,                        /**< its overview */
    GID_VSCROLL,                        /**< its vertical scroller */
    GID_HSCROLL                         /**< its horizontal scroller */
};

/** Menu commands. */
enum {
    MID_OPEN = 1,                       /**< choose another drawer */
    MID_REFRESH,                        /**< read the tree again */
    MID_ICONS,                          /**< show icon files */
    MID_QUIT                            /**< quit */
};

/** The menus. */
static struct NewMenu menus[] = {
    { NM_TITLE, (STRPTR)"Project",         NULL,        0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Open Drawer...",  (STRPTR)"O", 0, 0, (APTR)MID_OPEN },
    { NM_ITEM,  (STRPTR)"Refresh",         (STRPTR)"R", 0, 0, (APTR)MID_REFRESH },
    { NM_ITEM,  (STRPTR)"Show Icon Files", (STRPTR)"I", CHECKIT | MENUTOGGLE, 0, (APTR)MID_ICONS },
    { NM_ITEM,  NM_BARLABEL,               NULL,        0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Quit",            (STRPTR)"Q", 0, 0, (APTR)MID_QUIT },
    { NM_END,   NULL, NULL, 0, 0, NULL }
};

static struct Screen *screen;           /**< the public screen, locked */
static struct Window *win;              /**< the open window */
static Object *winobj;                  /**< the window object */
static Object *tree;                    /**< the dirtree.gadget */
static Object *editor;                  /**< the texteditor.gadget */
static Object *minimap;                 /**< the minimap.gadget */
static Object *status;                  /**< the status line */

/** A scroller of the editor, with the state both showed last. */
struct Bar {
    Object *scroller;                   /**< the scroller.gadget */
    ULONG entries_tag;                  /**< the editor's attribute for the total */
    ULONG visible_tag;                  /**< that for the visible part */
    ULONG first_tag;                    /**< that for the position */
    ULONG entries;                      /**< the total shown last */
    ULONG visible;                      /**< the visible part shown last */
    ULONG first;                        /**< the editor's position then */
    ULONG top;                          /**< the scroller's, which may be limited */
};
/** The vertical scroller. */
static struct Bar vbar = { NULL, GA_TEXTEDITOR_Prop_Entries, GA_TEXTEDITOR_Prop_Visible, GA_TEXTEDITOR_Prop_First, 1, 1, 0, 0 };
/** The horizontal scroller. */
static struct Bar hbar = { NULL, GA_TEXTEDITOR_HProp_Entries, GA_TEXTEDITOR_HProp_Visible, GA_TEXTEDITOR_HProp_First, 1, 1, 0, 0 };
static BYTE scroll_signal = -1;         /**< signal of the scrollers while they are dragged */

static LONG view_pen = -1;              /**< the visible part in the minimap, -1 = none */
static LONG source_pen = -1;            /**< C sources in the tree, -1 = none */
static LONG comment_pen = -1;           /**< comments in the minimap, -1 = none */

static struct Hook tree_hook;           /**< DIRTREE_PenHook */
static struct Hook minimap_hook;        /**< MINIMAP_ColorHook */
static struct Hook idcmp_hook;          /**< WINDOW_IDCMPHook */

static ULONG scroll_top;                /**< line chosen in the minimap */
static BOOL scroll_wanted;              /**< scroll_top is new */

/**
 * @brief Show an error in a requester.
 * @param text Format with one %s.
 * @param arg Its argument.
 */
static void message(const char *text, const char *arg)
{
    struct EasyStruct es;
    es.es_StructSize = sizeof(es);
    es.es_Flags = 0;
    es.es_Title = (STRPTR)"GadgetDemo";
    es.es_TextFormat = (STRPTR)text;
    es.es_GadgetFormat = (STRPTR)"OK";
    EasyRequest(win, &es, NULL, (ULONG)arg);
}

/**
 * @brief Show a text in the status line.
 * @param text The text; it is copied, as button.gadget keeps the pointer.
 */
static void set_status(const char *text)
{
    static char shown[PATH_SIZE];
    strncpy(shown, text, sizeof(shown) - 1);
    SetGadgetAttrs((struct Gadget *)status, win, NULL, GA_Text, (ULONG)shown, TAG_END);
}

/* ---- the hooks -------------------------------------------------------- */

/**
 * @brief DIRTREE_PenHook: C sources and headers get a colour of their own.
 *
 * Called for every entry when it is read, on this program's process.
 *
 * @param hook The hook.
 * @param obj The tree.
 * @param msg The entry.
 * @return The pen, -1 for the normal one.
 */
static ULONG tree_pen(struct Hook *hook, Object *obj, struct DirTreePenMsg *msg)
{
    size_t length = strlen((const char *)msg->dtpm_Name);
    const char *end;
    (void)hook;
    (void)obj;
    if (msg->dtpm_Directory || length < 3) return (ULONG)-1;
    end = (const char *)msg->dtpm_Name + length - 2;
    if (end[0] == '.' && (end[1] == 'c' || end[1] == 'h')) return (ULONG)source_pen;
    return (ULONG)-1;
}

/**
 * @brief MINIMAP_ColorHook: C comments get a colour of their own.
 *
 * Called on the minimap's render process for one line after the other: no
 * DOS and no Intuition here. The state passed from line to line tells
 * whether a comment goes on. The pens are preset to the text pen.
 *
 * @param hook The hook.
 * @param obj The minimap.
 * @param msg The line.
 * @return The state for the next line: 1 inside a comment.
 */
static ULONG minimap_line(struct Hook *hook, Object *obj, struct MinimapLineMsg *msg)
{
    const char *text = (const char *)msg->mlm_Text;
    ULONG i, inside = msg->mlm_State;
    (void)hook;
    (void)obj;
    if (comment_pen < 0) return 0;
    for (i = 0; i < msg->mlm_Length; ++i) {
        /* the text ends with a NUL, so text[i + 1] can always be read */
        if (!inside && text[i] == '/' && text[i + 1] == '*') {
            inside = 1;
            msg->mlm_Pens[i++] = (UBYTE)comment_pen;    /* so that this is not an end already */
        } else if (inside && text[i] == '*' && text[i + 1] == '/') {
            inside = 0;
            msg->mlm_Pens[i++] = (UBYTE)comment_pen;
        } else if (!inside) continue;
        msg->mlm_Pens[i] = (UBYTE)comment_pen;
    }
    return inside;
}

/**
 * @brief WINDOW_IDCMPHook: take the notifications of the minimap.
 *
 * A click or drag arrives as IDCMP_IDCMPUPDATE (ICA_TARGET is
 * ICTARGET_IDCMP) with the attributes as a tag list, which is valid only
 * here. The event loop scrolls the editor afterwards.
 *
 * @param hook The hook.
 * @param obj The window object.
 * @param msg The message.
 * @return Not used.
 */
static ULONG idcmp_entry(struct Hook *hook, Object *obj, struct IntuiMessage *msg)
{
    (void)hook;
    (void)obj;
    if (msg->Class == IDCMP_IDCMPUPDATE) {
        struct TagItem *top = FindTagItem(MINIMAP_Top, (struct TagItem *)msg->IAddress);
        if (top != NULL) {
            scroll_top = top->ti_Data;
            scroll_wanted = TRUE;
        }
    }
    return 0;
}

/**
 * @brief Prepare a hook for a function with C arguments.
 * @param hook The hook.
 * @param function The function, called with (hook, object, message).
 */
static void init_hook(struct Hook *hook, ULONG (*function)())
{
    hook->h_Entry = (ULONG (*)())HookEntry;
    hook->h_SubEntry = function;
    hook->h_Data = NULL;
}

/* ---- the classes ------------------------------------------------------ */

/**
 * @brief Get the drawer that holds the program's drawer: in the archive the
 *        one with Classes and Developer.
 * @param[out] path Buffer of PATH_SIZE bytes.
 * @return FALSE if there is none.
 */
static BOOL drawer_above(char *path)
{
    BPTR lock, parent;
    BOOL ok = FALSE;
    if ((lock = Lock((STRPTR)"PROGDIR:", ACCESS_READ)) == 0) return FALSE;
    if ((parent = ParentDir(lock)) != 0) {
        ok = NameFromLock(parent, (STRPTR)path, PATH_SIZE) != 0;
        UnLock(parent);
    }
    UnLock(lock);
    return ok;
}

/**
 * @brief Open one of the two classes: installed, next to the program or, as
 *        in the archive, in Classes/Gadgets beside its drawer.
 *
 * A program that brings the classes along would look into
 * PROGDIR:Classes/Gadgets/ instead.
 *
 * @param name The file name of the class.
 * @param version_needed The version of its header.
 * @return The class library, or NULL.
 */
static struct Library *open_class(const char *name, ULONG version_needed)
{
    char path[PATH_SIZE];
    struct Library *lib;
    strcpy(path, "gadgets/");
    strcat(path, name);
    if ((lib = OpenLibrary((STRPTR)path, version_needed)) != NULL) return lib;
    strcpy(path, "PROGDIR:");
    strcat(path, name);
    if ((lib = OpenLibrary((STRPTR)path, version_needed)) != NULL) return lib;
    if (!drawer_above(path) || !AddPart((STRPTR)path, (STRPTR)"Classes/Gadgets", sizeof(path)) ||
        !AddPart((STRPTR)path, (STRPTR)name, sizeof(path))) return NULL;
    return OpenLibrary((STRPTR)path, version_needed);
}

/** @brief Close the libraries and classes, those opened last first. */
static void close_libraries(void)
{
    if (MinimapBase != NULL) CloseLibrary(MinimapBase);
    if (DirTreeBase != NULL) CloseLibrary(DirTreeBase);
    if (TextFieldBase != NULL) CloseLibrary(TextFieldBase);
    if (ScrollerBase != NULL) CloseLibrary(ScrollerBase);
    if (ListBrowserBase != NULL) CloseLibrary(ListBrowserBase);
    if (LayoutBase != NULL) CloseLibrary(LayoutBase);
    if (ButtonBase != NULL) CloseLibrary(ButtonBase);
    if (WindowBase != NULL) CloseLibrary(WindowBase);
    if (AslBase != NULL) CloseLibrary(AslBase);
}

/**
 * @brief Open the libraries and classes; names a missing one in a requester.
 * @return FALSE if one is missing.
 */
static BOOL open_libraries(void)
{
    const char *missing = NULL;
    if ((AslBase = OpenLibrary((STRPTR)"asl.library", 39)) == NULL) missing = "asl.library";
    else if ((WindowBase = OpenLibrary((STRPTR)"window.class", 47)) == NULL) missing = "window.class";
    else if ((ButtonBase = OpenLibrary((STRPTR)"gadgets/button.gadget", 47)) == NULL) missing = "button.gadget";
    else if ((LayoutBase = OpenLibrary((STRPTR)"gadgets/layout.gadget", 47)) == NULL) missing = "layout.gadget";
    else if ((ListBrowserBase = OpenLibrary((STRPTR)"gadgets/listbrowser.gadget", 47)) == NULL) missing = "listbrowser.gadget";
    else if ((ScrollerBase = OpenLibrary((STRPTR)"gadgets/scroller.gadget", 47)) == NULL) missing = "scroller.gadget";
    else if ((TextFieldBase = OpenLibrary((STRPTR)"gadgets/texteditor.gadget", 47)) == NULL) missing = "texteditor.gadget";
    else if ((DirTreeBase = open_class(DIRTREE_CLASSNAME, DIRTREE_VERSION)) == NULL) missing = DIRTREE_CLASSNAME;
    else if ((MinimapBase = open_class(MINIMAP_CLASSNAME, MINIMAP_VERSION)) == NULL) missing = MINIMAP_CLASSNAME;
    if (missing != NULL) message("%s is missing or too old.", missing);
    return missing == NULL;
}

/* ---- the window ------------------------------------------------------- */

/**
 * @brief Obtain a pen of the screen.
 * @param rgb The colour, 0xRRGGBB.
 * @return The pen, or -1.
 */
static LONG obtain_pen(ULONG rgb)
{
    struct TagItem tags[2];
    tags[0].ti_Tag = OBP_Precision;
    tags[0].ti_Data = PRECISION_GUI;
    tags[1].ti_Tag = TAG_END;
    tags[1].ti_Data = 0;
    return ObtainBestPenA(screen->ViewPort.ColorMap, ((rgb >> 16) & 0xff) * 0x01010101UL,
                          ((rgb >> 8) & 0xff) * 0x01010101UL, (rgb & 0xff) * 0x01010101UL, tags);
}

/**
 * @brief Close the window and free what belongs to it.
 *
 * The minimap reads the editor in its own process, so it is disconnected
 * before the window disposes of the editor.
 */
static void close_window(void)
{
    if (winobj != NULL) {
        SetGadgetAttrs((struct Gadget *)minimap, win, NULL, MINIMAP_TextEditor, 0, TAG_END);
        DisposeObject(winobj);              /* closes the window, frees the gadgets */
        winobj = NULL;
        win = NULL;
    }
    if (screen != NULL) {
        if (view_pen >= 0) ReleasePen(screen->ViewPort.ColorMap, (ULONG)view_pen);
        if (source_pen >= 0) ReleasePen(screen->ViewPort.ColorMap, (ULONG)source_pen);
        if (comment_pen >= 0) ReleasePen(screen->ViewPort.ColorMap, (ULONG)comment_pen);
        view_pen = source_pen = comment_pen = -1;
        UnlockPubScreen(NULL, screen);
        screen = NULL;
    }
    if (scroll_signal >= 0) FreeSignal(scroll_signal);
    scroll_signal = -1;
}

/**
 * @brief Create a scroller.
 *
 * While the user drags it, it signals this task, which then reads its
 * position (follow_scroller()).
 *
 * @param id The gadget ID.
 * @param orientation SCROLLER_VERTICAL or SCROLLER_HORIZONTAL.
 * @return The scroller, or NULL.
 */
static Object *new_scroller(ULONG id, ULONG orientation)
{
    return NewObject(SCROLLER_GetClass(), NULL,
        GA_ID, id,
        GA_RelVerify, TRUE,
        GA_Immediate, TRUE,
        GA_FollowMouse, TRUE,
        SCROLLER_Orientation, orientation,
        SCROLLER_Arrows, TRUE,
        SCROLLER_SignalTask, (ULONG)FindTask(NULL),
        SCROLLER_SignalTaskBit, 1UL << scroll_signal,
        SCROLLER_Total, 1,
        SCROLLER_Visible, 1,
        TAG_END);
}

/** @brief Dispose of an object without a parent. @param obj The object or NULL. */
static void dispose(Object *obj)
{
    if (obj != NULL) DisposeObject(obj);
}

/**
 * @brief Create the gadgets and open the window.
 * @return FALSE if that failed; close_window() frees the rest.
 */
static BOOL open_window(void)
{
    Object *row = NULL, *text = NULL, *columns = NULL, *root = NULL;

    if ((scroll_signal = AllocSignal(-1)) < 0) return FALSE;
    if ((screen = LockPubScreen(NULL)) == NULL) return FALSE;
    view_pen = obtain_pen(0x888888);        /* a little darker than the background */
    source_pen = obtain_pen(0x0038c0);
    comment_pen = obtain_pen(0x208030);
    init_hook(&tree_hook, (ULONG (*)())tree_pen);
    init_hook(&minimap_hook, (ULONG (*)())minimap_line);
    init_hook(&idcmp_hook, (ULONG (*)())idcmp_entry);

    /* the attributes of listbrowser.gadget may be used as well */
    tree = NewObject(DIRTREE_GetClass(), NULL,
        GA_ID, GID_TREE,
        GA_RelVerify, TRUE,                 /* it reports with GADGETUP */
        LISTBROWSER_AutoFit, TRUE,
        LISTBROWSER_HorizontalProp, TRUE,
        LISTBROWSER_AutoWheel, TRUE,
        DIRTREE_PenHook, (ULONG)&tree_hook,
        TAG_END);
    editor = NewObject(TEXTEDITOR_GetClass(), NULL,
        GA_ID, GID_EDITOR,
        GA_RelVerify, TRUE,
        GA_TEXTEDITOR_FixedFont, TRUE,
        GA_TEXTEDITOR_WrapBorder, 0,
        GA_TEXTEDITOR_HorizontalScroll, TRUE,
        TAG_END);
    minimap = NewObject(MINIMAP_GetClass(), NULL,
        GA_ID, GID_MINIMAP,
        GA_RelVerify, TRUE,
        ICA_TARGET, (ULONG)ICTARGET_IDCMP,         /* clicks and drags: idcmp_entry() */
        MINIMAP_ColorHook, (ULONG)&minimap_hook,
        MINIMAP_ViewFillPen, (ULONG)view_pen,   /* else only a frame shows the visible part */
        TAG_END);
    vbar.scroller = new_scroller(GID_VSCROLL, SCROLLER_VERTICAL);
    hbar.scroller = new_scroller(GID_HSCROLL, SCROLLER_HORIZONTAL);
    status = NewObject(BUTTON_GetClass(), NULL,
        GA_ReadOnly, TRUE,
        GA_Underscore, 0,                   /* names may hold a '_'; before GA_Text */
        GA_Text, (ULONG)"Double-click a file to show it.",
        BUTTON_Justification, BCJ_LEFT,
        TAG_END);
    if (editor != NULL && vbar.scroller != NULL)
        row = NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
            LAYOUT_SpaceInner, FALSE,
            LAYOUT_AddChild, (ULONG)editor,
            LAYOUT_AddChild, (ULONG)vbar.scroller,
            CHILD_WeightedWidth, 0,
            TAG_END);
    if (row != NULL && hbar.scroller != NULL)
        text = NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
            LAYOUT_SpaceInner, FALSE,
            LAYOUT_AddChild, (ULONG)row,
            LAYOUT_AddChild, (ULONG)hbar.scroller,
            CHILD_WeightedHeight, 0,
            TAG_END);
    if (text != NULL && tree != NULL && minimap != NULL && status != NULL)
        columns = NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_HORIZ,
            LAYOUT_AddChild, (ULONG)tree,
            CHILD_MinWidth, 80,
            CHILD_WeightedWidth, 25,
            CHILD_WeightBar, TRUE,
            LAYOUT_AddChild, (ULONG)text,
            CHILD_WeightedWidth, 60,
            CHILD_WeightBar, TRUE,
            LAYOUT_AddChild, (ULONG)minimap,
            CHILD_MinWidth, 40,
            CHILD_WeightedWidth, 15,
            TAG_END);
    if (columns != NULL)
        root = NewObject(LAYOUT_GetClass(), NULL,
            LAYOUT_Orientation, LAYOUT_ORIENT_VERT,
            LAYOUT_SpaceOuter, TRUE,
            LAYOUT_AddChild, (ULONG)columns,
            LAYOUT_AddChild, (ULONG)status,
            CHILD_WeightedHeight, 0,
            TAG_END);
    if (root == NULL) {
        /* a parent disposes of its children: only what has none is left */
        dispose(status);
        if (columns != NULL) dispose(columns);
        else {
            dispose(minimap);
            dispose(tree);
            if (text != NULL) dispose(text);
            else {
                dispose(hbar.scroller);
                if (row != NULL) dispose(row);
                else {
                    dispose(vbar.scroller);
                    dispose(editor);
                }
            }
        }
        return FALSE;
    }

    winobj = NewObject(WINDOW_GetClass(), NULL,
        WA_Title, (ULONG)"GadgetDemo",
        WA_PubScreen, (ULONG)screen,
        WA_DragBar, TRUE,
        WA_DepthGadget, TRUE,
        WA_CloseGadget, TRUE,
        WA_SizeGadget, TRUE,
        WA_Activate, TRUE,
        WA_SmartRefresh, TRUE,              /* the list and the editor scroll by copying */
        WA_InnerWidth, 560,
        WA_InnerHeight, 300,
        /* these wake the event loop after the size of the minimap changed:
         * a new window size, a moved weight bar */
        WA_IDCMP, IDCMP_NEWSIZE | IDCMP_MOUSEMOVE,
        WINDOW_Position, WPOS_CENTERSCREEN,
        WINDOW_NewMenu, (ULONG)menus,
        WINDOW_MenuUserData, WGUD_IGNORE,
        WINDOW_IDCMPHook, (ULONG)&idcmp_hook,
        WINDOW_IDCMPHookBits, IDCMP_IDCMPUPDATE,
        WINDOW_ParentGroup, (ULONG)root,
        TAG_END);
    if (winobj == NULL) {
        DisposeObject(root);
        return FALSE;
    }
    if ((win = (struct Window *)DoMethod(winobj, WM_OPEN, NULL)) == NULL) return FALSE;
    SetGadgetAttrs((struct Gadget *)minimap, win, NULL, MINIMAP_TextEditor, (ULONG)editor, TAG_END);
    return TRUE;
}

/* ---- the commands ----------------------------------------------------- */

/**
 * @brief Read a text file.
 * @param path The file.
 * @param[out] error Why it cannot be shown.
 * @return The text with a NUL at its end, to be freed with FreeVec(), or NULL.
 */
static char *read_text(const char *path, const char **error)
{
    char *text = NULL;
    LONG size;
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);

    *error = "The file cannot be read.";
    if (file == 0) return NULL;
    if (Seek(file, 0, OFFSET_END) >= 0 && (size = Seek(file, 0, OFFSET_BEGINNING)) >= 0) {
        if (size > MAX_FILE) *error = "The file is too big for this example.";
        else if ((text = AllocVec((ULONG)size + 1, MEMF_ANY)) == NULL) *error = "Not enough memory.";
        else if (Read(file, text, size) != size) {
            FreeVec(text);
            text = NULL;
        } else {
            text[size] = '\0';
            if (strlen(text) != (size_t)size) {     /* a NUL within the file */
                *error = "This is not a text file.";
                FreeVec(text);
                text = NULL;
            }
        }
    }
    Close(file);
    return text;
}

/**
 * @brief Show a file in the editor and the minimap.
 * @param path The file.
 */
static void show_file(const char *path)
{
    const char *error;
    char *text = read_text(path, &error);
    if (text == NULL) {
        set_status(error);
        return;
    }
    SetGadgetAttrs((struct Gadget *)editor, win, NULL,
                   GA_TEXTEDITOR_Contents, (ULONG)text,     /* copied */
                   GA_TEXTEDITOR_HasChanged, FALSE, TAG_END);
    FreeVec(text);
    SetGadgetAttrs((struct Gadget *)minimap, win, NULL, MINIMAP_TextChanged, TRUE, TAG_END);
    set_status(path);
}

/**
 * @brief Show a drawer in the tree.
 * @param path The drawer.
 */
static void show_drawer(const char *path)
{
    ULONG result = DIRTREE_ST_FAILED;
    SetGadgetAttrs((struct Gadget *)tree, win, NULL, DIRTREE_Root, (ULONG)path, TAG_END);
    GetAttr(DIRTREE_Status, tree, &result);
    if (result == DIRTREE_ST_FAILED) message("The drawer \"%s\" cannot be read.", path);
}

/** @brief Let the user choose a drawer for the tree. */
static void choose_drawer(void)
{
    char path[PATH_SIZE];
    STRPTR root = NULL;
    struct FileRequester *req;
    GetAttr(DIRTREE_Root, tree, (ULONG *)&root);
    req = AllocAslRequestTags(ASL_FileRequest,
        ASLFR_TitleText, (ULONG)"Choose a drawer",
        ASLFR_Window, (ULONG)win,
        ASLFR_SleepWindow, TRUE,
        ASLFR_DrawersOnly, TRUE,
        ASLFR_InitialDrawer, (ULONG)(root != NULL ? root : (STRPTR)""),
        TAG_END);
    if (req == NULL) return;
    if (AslRequest(req, NULL)) {
        strncpy(path, (const char *)req->fr_Drawer, sizeof(path) - 1);
        path[sizeof(path) - 1] = '\0';
        show_drawer(path);
    }
    FreeAslRequest(req);
}

/**
 * @brief Let the tree do what its GADGETUP reported.
 *
 * The gadget must not use DOS while Intuition handles the input. It only
 * reports a double-click; setting DIRTREE_HandleEvent makes it read the
 * drawer here, on the program's process.
 */
static void handle_tree(void)
{
    ULONG event = DIRTREE_EV_NONE;
    STRPTR path = NULL;
    SetGadgetAttrs((struct Gadget *)tree, win, NULL, DIRTREE_HandleEvent, TRUE, TAG_END);
    GetAttr(DIRTREE_Event, tree, &event);
    if (event != DIRTREE_EV_ACTIVATE) return;
    GetAttr(DIRTREE_ActivePath, tree, (ULONG *)&path);
    if (path != NULL) show_file((const char *)path);
}

/**
 * @brief Scroll the editor.
 * @param tag GA_TEXTEDITOR_Prop_First or GA_TEXTEDITOR_HProp_First.
 * @param first The new position.
 */
static void scroll_to(ULONG tag, ULONG first)
{
    SetGadgetAttrs((struct Gadget *)editor, win, NULL, tag, first, TAG_END);
    RefreshGList((struct Gadget *)editor, win, NULL, 1);
}

/** @brief Scroll the editor to the line chosen in the minimap. */
static void scroll_editor(void)
{
    if (!scroll_wanted) return;
    scroll_wanted = FALSE;
    scroll_to(GA_TEXTEDITOR_Prop_First, scroll_top);
}

/**
 * @brief Scroll the editor if the user moved a scroller.
 *
 * The position is compared with the one shown last, not with the editor's:
 * the editor may have been scrolled with the keyboard or the mouse wheel.
 *
 * @param bar The scroller.
 */
static void follow_scroller(struct Bar *bar)
{
    ULONG top = bar->top;
    GetAttr(SCROLLER_Top, bar->scroller, &top);
    if (top == bar->top) return;
    bar->top = top;
    scroll_to(bar->first_tag, top);
    GetAttr(bar->first_tag, editor, &bar->first);
}

/**
 * @brief Bring a scroller up to date if the editor's state changed.
 *
 * After follow_scroller() there is nothing to do, so a scroller is not
 * written to while the user drags it: its knob would jump.
 *
 * @param bar The scroller.
 */
static void update_scroller(struct Bar *bar)
{
    ULONG entries = 1, visible = 1, first = 0;
    GetAttr(bar->entries_tag, editor, &entries);
    GetAttr(bar->visible_tag, editor, &visible);
    GetAttr(bar->first_tag, editor, &first);
    if (entries == 0) entries = 1;
    if (visible == 0) visible = 1;
    if (entries == bar->entries && visible == bar->visible && first == bar->first) return;
    bar->entries = entries;
    bar->visible = visible;
    bar->first = first;
    SetGadgetAttrs((struct Gadget *)bar->scroller, win, NULL,
                   SCROLLER_Total, entries, SCROLLER_Visible, visible, SCROLLER_Top, first, TAG_END);
    GetAttr(SCROLLER_Top, bar->scroller, &bar->top);
}

/**
 * @brief Carry out a menu item.
 * @param item The item.
 * @return FALSE to quit.
 */
static BOOL handle_menu(struct MenuItem *item)
{
    switch ((ULONG)GTMENUITEM_USERDATA(item)) {
        case MID_OPEN:
            choose_drawer();
            break;
        case MID_REFRESH:               /* for file systems without notification */
            SetGadgetAttrs((struct Gadget *)tree, win, NULL, DIRTREE_Refresh, DIRTREE_RF_ALL, TAG_END);
            break;
        case MID_ICONS:
            SetGadgetAttrs((struct Gadget *)tree, win, NULL,
                           DIRTREE_HideIcons, (item->Flags & CHECKED) == 0, TAG_END);
            break;
        case MID_QUIT:
            return FALSE;
        default:
            break;
    }
    return TRUE;
}

/** @brief Handle the input until the user quits. */
static void event_loop(void)
{
    ULONG window_mask = 0, tree_mask = 0, minimap_mask = 0, signals, result, changed;
    BOOL running = TRUE;
    WORD code;

    GetAttr(WINDOW_SigMask, winobj, &window_mask);
    GetAttr(DIRTREE_SignalMask, tree, &tree_mask);
    GetAttr(MINIMAP_SignalMask, minimap, &minimap_mask);

    while (running) {
        signals = Wait(window_mask | tree_mask | minimap_mask | (1UL << scroll_signal) | SIGBREAKF_CTRL_C);
        if (signals & SIGBREAKF_CTRL_C) break;

        /* a drawer that is shown changed on disk */
        if (signals & tree_mask)
            SetGadgetAttrs((struct Gadget *)tree, win, NULL, DIRTREE_Refresh, DIRTREE_RF_CHANGED, TAG_END);

        while ((result = DoMethod(winobj, WM_HANDLEINPUT, &code)) != WMHI_LASTMSG) {
            switch (result & WMHI_CLASSMASK) {
                case WMHI_CLOSEWINDOW:
                    running = FALSE;
                    break;
                case WMHI_GADGETUP:
                    if ((result & WMHI_GADGETMASK) == GID_TREE) handle_tree();
                    break;
                case WMHI_MENUPICK: {
                    struct Menu *strip = NULL;
                    struct MenuItem *item = NULL;
                    GetAttr(WINDOW_MenuStrip, winobj, (ULONG *)&strip);
                    if (strip != NULL) item = ItemAddress(strip, (UWORD)(result & WMHI_MENUMASK));
                    if (item != NULL && !handle_menu(item)) running = FALSE;
                    break;
                }
                default:
                    break;
            }
        }

        /* After every batch of events: the minimap does not see by itself
         * that the text changed or was scrolled. MINIMAP_Update starts a
         * render job only if something did, and shows a finished picture.
         * The editor does not report its scrolling either. */
        follow_scroller(&vbar);
        follow_scroller(&hbar);
        scroll_editor();
        update_scroller(&vbar);
        update_scroller(&hbar);
        changed = FALSE;
        GetAttr(GA_TEXTEDITOR_HasChanged, editor, &changed);
        if (changed) {
            SetGadgetAttrs((struct Gadget *)editor, win, NULL, GA_TEXTEDITOR_HasChanged, FALSE, TAG_END);
            SetGadgetAttrs((struct Gadget *)minimap, win, NULL, MINIMAP_TextChanged, TRUE, TAG_END);
        }
        SetGadgetAttrs((struct Gadget *)minimap, win, NULL, MINIMAP_Update, TRUE, TAG_END);
    }
}

/**
 * @brief Find out which drawer to show first.
 * @param[out] path Buffer of PATH_SIZE bytes.
 * @return FALSE if the arguments are wrong.
 */
static BOOL start_drawer(char *path)
{
    path[0] = '\0';
    if (_WBenchMsg != NULL) {
        /* the second argument is an icon chosen with shift */
        if (_WBenchMsg->sm_NumArgs > 1) {
            struct WBArg *arg = &_WBenchMsg->sm_ArgList[1];
            if (arg->wa_Lock == 0 || !NameFromLock(arg->wa_Lock, (STRPTR)path, PATH_SIZE) ||
                !AddPart((STRPTR)path, arg->wa_Name, PATH_SIZE)) path[0] = '\0';
        }
    } else {
        LONG args[1] = { 0 };
        struct RDArgs *rda = ReadArgs((STRPTR)"DRAWER", args, NULL);
        if (rda == NULL) {
            PrintFault(IoErr(), (STRPTR)"GadgetDemo");
            return FALSE;
        }
        if (args[0] != 0) {
            strncpy(path, (const char *)args[0], PATH_SIZE - 1);
            path[PATH_SIZE - 1] = '\0';
        }
        FreeArgs(rda);
    }
    if (path[0] == '\0' && !drawer_above(path)) strcpy(path, "SYS:");
    return TRUE;
}

/**
 * @brief The program.
 * @return RETURN_OK or RETURN_FAIL.
 */
int main(void)
{
    char path[PATH_SIZE];
    int rc = RETURN_FAIL;

    if (!start_drawer(path)) return RETURN_FAIL;
    if (open_libraries()) {
        if (open_window()) {
            BPTR source;
            show_drawer(path);
            /* its own source as the first text, if it is there */
            if ((source = Lock((STRPTR)"PROGDIR:GadgetDemo.c", ACCESS_READ)) != 0) {
                UnLock(source);
                show_file("PROGDIR:GadgetDemo.c");
            }
            update_scroller(&vbar);
            update_scroller(&hbar);
            SetGadgetAttrs((struct Gadget *)minimap, win, NULL, MINIMAP_Update, TRUE, TAG_END);
            event_loop();
            rc = RETURN_OK;
        } else message("%s", "The window cannot be opened.");
        close_window();
    }
    close_libraries();
    return rc;
}
