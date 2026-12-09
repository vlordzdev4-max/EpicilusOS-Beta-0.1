#include "settings.h"
#include "lvgl.h"

static lv_obj_t * settings_window = NULL;

/*
 * Dil secimi degistiginde cagrilir
 */
static void lang_event_cb(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * target = lv_event_get_target(e);

    if (code == LV_EVENT_CLICKED) {
        const char * txt = lv_label_get_text(lv_obj_get_child(target, 0));

        lv_label_set_text(lv_obj_get_child(settings_window, 2),
                          txt);
    }
}

/*
 * Tema secimi degistiginde cagrilir
 */
static void theme_event_cb(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_CLICKED) {
        lv_obj_t * target = lv_event_get_target(e);
        const char * txt = lv_label_get_text(lv_obj_get_child(target, 0));
        lv_label_set_text(lv_obj_get_child(settings_window, 3), txt);
    }
}

void settings_init(void) {
    // Ayarlar penceresini olustur
    settings_window = lv_obj_create(lv_scr_act());
    lv_obj_set_size(settings_window, 460, 340);
    lv_obj_align(settings_window, LV_ALIGN_CENTER, 0, 0);

    // Koyu tema & frosted glass stili
    lv_obj_set_style_radius(settings_window, 12, 0);
    lv_obj_set_style_bg_color(settings_window, lv_color_hex(0x141414), 0);
    lv_obj_set_style_bg_opa(settings_window, 230, 0);
    lv_obj_set_style_border_color(settings_window, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(settings_window, 30, 0);
    lv_obj_set_style_border_width(settings_window, 1, 0);
    lv_obj_clear_flag(settings_window, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(settings_window, LV_OBJ_FLAG_HIDDEN);

    // Pencere basligi
    lv_obj_t * title = lv_label_create(settings_window);
    lv_label_set_text(title, "Ayarlar");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFB300), 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 10, 8);

    // Dil secimi bolumu
    lv_obj_t * lang_label = lv_label_create(settings_window);
    lv_label_set_text(lang_label, "Dil:");
    lv_obj_set_style_text_color(lang_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_align(lang_label, LV_ALIGN_TOP_LEFT, 20, 40);

    lv_obj_t * lang_tr = lv_btn_create(settings_window);
    lv_obj_set_size(lang_tr, 80, 30);
    lv_obj_align(lang_tr, LV_ALIGN_TOP_LEFT, 20, 65);
    lv_obj_set_style_bg_color(lang_tr, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_radius(lang_tr, 6, 0);
    lv_obj_t * lang_tr_lbl = lv_label_create(lang_tr);
    lv_label_set_text(lang_tr_lbl, "Türkçe");
    lv_obj_center(lang_tr_lbl);
    lv_obj_add_event_cb(lang_tr, lang_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * lang_en = lv_btn_create(settings_window);
    lv_obj_set_size(lang_en, 80, 30);
    lv_obj_align(lang_en, LV_ALIGN_TOP_LEFT, 110, 65);
    lv_obj_set_style_bg_color(lang_en, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_radius(lang_en, 6, 0);
    lv_obj_t * lang_en_lbl = lv_label_create(lang_en);
    lv_label_set_text(lang_en_lbl, "English");
    lv_obj_center(lang_en_lbl);
    lv_obj_add_event_cb(lang_en, lang_event_cb, LV_EVENT_CLICKED, NULL);

    // Tema secimi bolumu
    lv_obj_t * theme_label = lv_label_create(settings_window);
    lv_label_set_text(theme_label, "Görünüm:");
    lv_obj_set_style_text_color(theme_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_align(theme_label, LV_ALIGN_TOP_LEFT, 20, 110);

    lv_obj_t * theme_dark = lv_btn_create(settings_window);
    lv_obj_set_size(theme_dark, 80, 30);
    lv_obj_align(theme_dark, LV_ALIGN_TOP_LEFT, 20, 135);
    lv_obj_set_style_bg_color(theme_dark, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_radius(theme_dark, 6, 0);
    lv_obj_t * theme_dark_lbl = lv_label_create(theme_dark);
    lv_label_set_text(theme_dark_lbl, "Karanlık");
    lv_obj_center(theme_dark_lbl);
    lv_obj_add_event_cb(theme_dark, theme_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * theme_light = lv_btn_create(settings_window);
    lv_obj_set_size(theme_light, 80, 30);
    lv_obj_align(theme_light, LV_ALIGN_TOP_LEFT, 110, 135);
    lv_obj_set_style_bg_color(theme_light, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_radius(theme_light, 6, 0);
    lv_obj_t * theme_light_lbl = lv_label_create(theme_light);
    lv_label_set_text(theme_light_lbl, "Aydınlık");
    lv_obj_center(theme_light_lbl);
    lv_obj_add_event_cb(theme_light, theme_event_cb, LV_EVENT_CLICKED, NULL);

    // Secilen secenek gosterimi
    lv_obj_t * sel_lang = lv_label_create(settings_window);
    lv_label_set_text(sel_lang, "Seçili dil: Türkçe");
    lv_obj_set_style_text_color(sel_lang, lv_color_hex(0x888888), 0);
    lv_obj_align(sel_lang, LV_ALIGN_TOP_LEFT, 20, 175);

    lv_obj_t * sel_theme = lv_label_create(settings_window);
    lv_label_set_text(sel_theme, "Seçili tema: Karanlık");
    lv_obj_set_style_text_color(sel_theme, lv_color_hex(0x888888), 0);
    lv_obj_align(sel_theme, LV_ALIGN_TOP_LEFT, 20, 205);

    // Kapat butonu
    lv_obj_t * close_btn = lv_btn_create(settings_window);
    lv_obj_set_size(close_btn, 100, 35);
    lv_obj_align(close_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_set_style_bg_color(close_btn, lv_color_hex(0x3A3A3A), 0);
    lv_obj_set_style_radius(close_btn, 8, 0);
    lv_obj_t * close_lbl = lv_label_create(close_btn);
    lv_label_set_text(close_lbl, "Kapat");
    lv_obj_center(close_lbl);
    lv_obj_add_event_cb(close_btn, settings_toggle, LV_EVENT_CLICKED, NULL);
}

void settings_toggle(void) {
    if (settings_window != NULL) {
        if (lv_obj_has_flag(settings_window, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_clear_flag(settings_window, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(settings_window, LV_OBJ_FLAG_HIDDEN);
        }
    }
}