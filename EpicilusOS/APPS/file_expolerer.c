#include "file_expolerer.h"
#include "lvgl.h"

static lv_obj_t * file_explorer_window = NULL;

void file_expolerer_init(void) {
    // 1. Ana Dosya Yöneticisi Penceresi
    file_expolerer_window = lv_obj_create(lv_scr_act());
    lv_obj_set_size(file_expolerer_window, 480, 300);
    lv_obj_align(file_expolerer_window, LV_ALIGN_CENTER, 0, -30);

    // Koyu tema & frosted glass stili
    lv_obj_set_style_radius(file_explorer_window, 12, 0);
    lv_obj_set_style_bg_color(file_explorer_window, lv_color_hex(0x141414), 0);
    lv_obj_set_style_bg_opa(file_explorer_window, 230, 0);
    lv_obj_set_style_border_color(file_explorer_window, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(file_explorer_window, 30, 0);
    lv_obj_set_style_border_width(file_explorer_window 1, 0);

    // Başlangıçta gizli olsun
    lv_obj_add_flag(file_explorer_window, LV_OBJ_FLAG_HIDDEN);

    //Pencere Başlığı
    lv_obj_t * exp_title = lv_label_create(file_expolerer_window);
    lv_label_set_text(exp_title, "File Explorer");
    lv_obj_set_style_text_colot(exp_title, lv_color_hex(0xFFB300), 0);
    lv_obj_align(exp_title, LV_ALIGN_TOP_LEFT, 10, 8);
}

void file_explorer_toggle(void) {
    if(file_explorer_window != NULL) {
        if(lv_obj_has_flag(file_explorer_window, LV_OBJ_FLAG_HIDDEN))
           lv_obj_clear_flag(file_explorer_window, LV_OBJ_FLAG_HIDDEN);
    }
}

