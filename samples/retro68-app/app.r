/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 Julio Gerchman
 *
 * Resources of the sample application: its icon family, made by png2rez,
 * and the resources that tell the Finder to use it (as in ssheven:
 * https://github.com/cy384/ssheven).
 */

#include "MacTypes.r"
#include "Dialogs.r"
#include "Finder.r"

/* The icon family, ID 128. png2rez wrote the files into the build
 * directory, where Rez runs; $$read includes their bytes (ADR-0009). */
data 'ICN#' (128) { $$read("app-ICN.bin") };
data 'icl4' (128) { $$read("app-icl4.bin") };
data 'icl8' (128) { $$read("app-icl8.bin") };
data 'ics#' (128) { $$read("app-ics.bin") };
data 'ics4' (128) { $$read("app-ics4.bin") };
data 'ics8' (128) { $$read("app-ics8.bin") };

/* The signature resource: type = the application's creator code, as in
 * add_application(... CREATOR "P2RZ" ...). Its string shows in Get Info. */
type 'P2RZ' as 'STR ';
resource 'P2RZ' (0, purgeable) {
    "png2rez sample application"
};

/* File reference: the application file (type APPL) uses local icon 0. */
resource 'FREF' (128, purgeable) {
    'APPL', 0, ""
};

/* Bundle: for creator P2RZ, local icon 0 is the icon family with ID 128,
 * and local FREF 0 is FREF 128. */
resource 'BNDL' (128, purgeable) {
    'P2RZ', 0,
    {
        'ICN#', {0, 128},
        'FREF', {0, 128}
    }
};

/* The alert shown when the application is launched: ^0 is the text
 * given to ParamText in main.c. */
resource 'ALRT' (128, purgeable) {
    {40, 40, 140, 360}, 128,
    { OK, visible, sound1; OK, visible, sound1; OK, visible, sound1; OK, visible, sound1 },
    alertPositionMainScreen
};

resource 'DITL' (128, purgeable) {
    {
        {70, 230, 90, 300}, Button { enabled, "OK" };
        {10, 70, 60, 310}, StaticText { disabled, "^0" }
    }
};
