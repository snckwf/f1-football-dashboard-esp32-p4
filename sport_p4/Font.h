/* ============================================================================
 *  Font - Montserrat of LVGL (ASCII and symbols) + accented, Turkish and Greek
 *  letters from font_ext_NN.c, used when a letter is not in the first one.
 *
 *  The font_ext files are made with lv_font_conv: the command is in their header.
 *  Montserrat and Manrope (Greek) are under the SIL Open Font License 1.1.
 * ========================================================================== */
#pragma once

#include <lvgl.h>

extern lv_font_t uiFont12, uiFont14, uiFont16, uiFont18, uiFont20, uiFont22, uiFont24, uiFont28;

/* before creating any object */
void fontBegin();
