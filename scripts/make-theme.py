#!/usr/bin/env python3
"""Finishes an Xcursor theme whose cursors/ holds one file per Android pointer.

Adds the names Linux toolkits ask for (the CSS / freedesktop names and the
older X11 names) as symlinks to the matching Android pointer icon, and writes
index.theme.

Usage: make-theme.py THEME_DIR
"""

import os
import sys

# Android pointer icon (PointerIcon.TYPE_*) -> names used on Linux for the
# same cursor. Android has no one-sided resize cursors, so the edge and corner
# names use the double arrows, as Chrome on Android does.
ALIASES = {
    "Arrow": ["default", "left_ptr", "arrow", "top_left_arrow"],
    "Hand": ["pointer", "hand", "hand1", "hand2", "pointing_hand"],
    "ContextMenu": ["context-menu"],
    "Help": ["help", "question_arrow", "whats_this", "left_ptr_help"],
    # Android has one busy cursor, used for both progress and wait.
    "Wait": ["wait", "watch", "progress", "left_ptr_watch", "half-busy"],
    "Cell": ["cell", "plus"],
    "Crosshair": ["crosshair", "cross", "tcross"],
    "Text": ["text", "xterm", "ibeam"],
    "VerticalText": ["vertical-text"],
    "Alias": ["alias", "link", "dnd-link"],
    "Copy": ["copy", "dnd-copy"],
    "AllScroll": ["all-scroll", "move", "fleur", "size_all"],
    "Nodrop": ["no-drop", "not-allowed", "forbidden", "crossed_circle",
               "circle", "dnd-no-drop"],
    "HorizontalDoubleArrow": ["ew-resize", "col-resize", "h_double_arrow",
                              "sb_h_double_arrow", "size_hor", "split_h",
                              "e-resize", "w-resize", "right_side", "left_side"],
    "VerticalDoubleArrow": ["ns-resize", "row-resize", "v_double_arrow",
                            "sb_v_double_arrow", "size_ver", "split_v",
                            "n-resize", "s-resize", "top_side", "bottom_side"],
    "TopRightDiagonalDoubleArrow": ["nesw-resize", "size_bdiag", "fd_double_arrow",
                                    "ne-resize", "sw-resize", "top_right_corner",
                                    "bottom_left_corner"],
    "TopLeftDiagonalDoubleArrow": ["nwse-resize", "size_fdiag", "bd_double_arrow",
                                   "nw-resize", "se-resize", "top_left_corner",
                                   "bottom_right_corner"],
    "ZoomIn": ["zoom-in"],
    "ZoomOut": ["zoom-out"],
    "Grab": ["grab", "openhand"],
    "Grabbing": ["grabbing", "closedhand", "dnd-move", "dnd-none"],
}

INDEX_THEME = """\
[Icon Theme]
Name=GoogleOS
Comment=Googlebook OS mouse pointers, rendered the way Android 17 draws them
"""


def main():
    theme = sys.argv[1]
    cursors = os.path.join(theme, "cursors")
    rendered = set(os.listdir(cursors))
    if rendered != set(ALIASES):
        sys.exit("rendered cursors do not match ALIASES: "
                 f"missing {sorted(set(ALIASES) - rendered)}, "
                 f"unmapped {sorted(rendered - set(ALIASES))}")

    for target, names in ALIASES.items():
        for name in names:
            os.symlink(target, os.path.join(cursors, name))

    with open(os.path.join(theme, "index.theme"), "w") as f:
        f.write(INDEX_THEME)


if __name__ == "__main__":
    main()
