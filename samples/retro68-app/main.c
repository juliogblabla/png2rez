/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 Julio Gerchman
 *
 * The smallest useful application: it exists to show its icon in the
 * Finder. Launched, it shows an alert and quits.
 */

#include <Dialogs.h>
#include <Fonts.h>
#include <Menus.h>
#include <QuickDraw.h>
#include <TextEdit.h>
#include <Windows.h>

int main(void)
{
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();

    ParamText((ConstStr255Param) "\pThis application's icon was made by png2rez.",
              (ConstStr255Param) "\p", (ConstStr255Param) "\p", (ConstStr255Param) "\p");
    NoteAlert(128, NULL);
    return 0;
}
