#include "Font.h"

LV_FONT_DECLARE(font_ext_12)
LV_FONT_DECLARE(font_ext_14)
LV_FONT_DECLARE(font_ext_16)
LV_FONT_DECLARE(font_ext_18)
LV_FONT_DECLARE(font_ext_20)
LV_FONT_DECLARE(font_ext_22)
LV_FONT_DECLARE(font_ext_24)
LV_FONT_DECLARE(font_ext_28)

lv_font_t uiFont12, uiFont14, uiFont16, uiFont18, uiFont20, uiFont22, uiFont24, uiFont28;

static void unisci(lv_font_t &f, const lv_font_t &base, const lv_font_t &ext)
{
    f = base;
    f.fallback = &ext;
}

void fontBegin()
{
    unisci(uiFont12, lv_font_montserrat_12, font_ext_12);
    unisci(uiFont14, lv_font_montserrat_14, font_ext_14);
    unisci(uiFont16, lv_font_montserrat_16, font_ext_16);
    unisci(uiFont18, lv_font_montserrat_18, font_ext_18);
    unisci(uiFont20, lv_font_montserrat_20, font_ext_20);
    unisci(uiFont22, lv_font_montserrat_22, font_ext_22);
    unisci(uiFont24, lv_font_montserrat_24, font_ext_24);
    unisci(uiFont28, lv_font_montserrat_28, font_ext_28);
}
