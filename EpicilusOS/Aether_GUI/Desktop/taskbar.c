#include "taskbar.h"
#include "battery_driver.h"
#include "lvgl.h"
#include <stdio.h>
#include "APPS/file_explorer.h"
#include "apps/settings.h"


static lv_obj_t * taskbar_capsule = NULL;
static lv_obj_t * start_menu = NULL;
static lv_obj_t * file_explorer_window = NULL; // File Explorer penceresi
static lv_obj_t * bat_bar = NULL;
static lv_obj_t * bat_label = NULL;

// Başlat tuşu olay işleyicisi (Menüyü açar/kapatır)
static void start_btn_event_cb(lv_event_t * e) {
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        if(start_menu != NULL) {
            // File Explorer açıksa çakışmaması için kapatılabilir veya bağımsız bırakılabilir
            if(lv_obj_has_flag(start_menu, LV_OBJ_FLAG_HIDDEN)) {
                lv_obj_clear_flag(start_menu, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_add_flag(start_menu, LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
}

// File Explorer ikonuna tıklandığında pencereyi açıp/kapatan (toggle) fonksiyon
static void explorer_btn_event_cb(lv_event_t * e) {
    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        if(file_explorer_window != NULL) {
            if(lv_obj_has_flag(file_explorer_window, LV_OBJ_FLAG_HIDDEN)) {
                lv_obj_clear_flag(file_explorer_window, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_add_flag(file_explorer_window, LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
}

// Çizilmiş File Explorer İkonu (Butonu oluşturur ve tıklama olayını bağlar)
static lv_obj_t * create_custom_folder_icon(lv_obj_t * parent) {
    lv_obj_t * btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 36, 36);
    lv_obj_set_style_radius(btn, 18, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x1F1F1F), 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x3A3A3A), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    
    // Tıklama olayını buraya bağlıyoruz
    lv_obj_add_event_cb(btn, explorer_btn_event_cb, LV_EVENT_CLICKED, NULL);

    // Klasörün arka gövdesi
    lv_obj_t * folder_back = lv_obj_create(btn);
    lv_obj_set_size(folder_back, 18, 12);
    lv_obj_align(folder_back, LV_ALIGN_CENTER, 0, 2);
    lv_obj_set_style_bg_color(folder_back, lv_color_hex(0xFFB300), 0);
    lv_obj_set_style_radius(folder_back, 2, 0);
    lv_obj_set_style_border_width(folder_back, 0, 0);
    lv_obj_clear_flag(folder_back, LV_OBJ_FLAG_SCROLLABLE);

    // Klasörün sekme kısmı
    lv_obj_t * folder_tab = lv_obj_create(btn);
    lv_obj_set_size(folder_tab, 8, 4);
    lv_obj_align(folder_tab, LV_ALIGN_TOP_LEFT, 10, 8);
    lv_obj_set_style_bg_color(folder_tab, lv_color_hex(0xFFB300), 0);
    lv_obj_set_style_radius(folder_tab, 1, 0);
    lv_obj_set_style_border_width(folder_tab, 0, 0);
    lv_obj_clear_flag(folder_tab, LV_OBJ_FLAG_SCROLLABLE);

    // Klasörün ön kapağı
    lv_obj_t * folder_front = lv_obj_create(btn);
    lv_obj_set_size(folder_front, 18, 9);
    lv_obj_align(folder_front, LV_ALIGN_CENTER, 0, 3);
    lv_obj_set_style_bg_color(folder_front, lv_color_hex(0xFFCA28), 0);
    lv_obj_set_style_radius(folder_front, 2, 0);
    lv_obj_set_style_border_width(folder_front, 0, 0);
    lv_obj_clear_flag(folder_front, LV_OBJ_FLAG_SCROLLABLE);

    return btn;
}

void taskbar_init(void) {
    // --- 1. FILE EXPLORER PENCERESİ ---
    file_explorer_window = lv_obj_create(lv_scr_act());
    lv_obj_set_size(file_explorer_window, 480, 300);
    lv_obj_align(file_explorer_window, LV_ALIGN_CENTER, 0, -30);
    
    // Pencere için Koyu Tema & Frosted Glass Stili
    lv_obj_set_style_radius(file_explorer_window, 12, 0);
    lv_obj_set_style_bg_color(file_explorer_window, lv_color_hex(0x141414), 0);
    lv_obj_set_style_bg_opa(file_explorer_window, 230, 0);
    lv_obj_set_style_border_color(file_explorer_window, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(file_explorer_window, 30, 0);
    lv_obj_set_style_border_width(file_explorer_window, 1, 0);
    
    // Başlangıçta gizli olsun
    lv_obj_add_flag(file_explorer_window, LV_OBJ_FLAG_HIDDEN);

    // Pencere Başlığı
    lv_obj_t * exp_title = lv_label_create(file_explorer_window);
    lv_label_set_text(exp_title, "File Explorer - EpicilusOS");
    lv_obj_set_style_text_color(exp_title, lv_color_hex(0xFFB300), 0);
    lv_obj_align(exp_title, LV_ALIGN_TOP_LEFT, 10, 8);


    // --- 2. BAŞLAT MENÜSÜ ---
    start_menu = lv_obj_create(lv_scr_act());
    lv_obj_set_size(start_menu, 260, 320);
    lv_obj_align(start_menu, LV_ALIGN_BOTTOM_MID, -80, -78);
    
    lv_obj_set_style_radius(start_menu, 16, 0);
    lv_obj_set_style_bg_color(start_menu, lv_color_hex(0x161616), 0);
    lv_obj_set_style_bg_opa(start_menu, 220, 0);
    lv_obj_set_style_border_color(start_menu, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(start_menu, 25, 0);
    lv_obj_set_style_border_width(start_menu, 1, 0);
    lv_obj_clear_flag(start_menu, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(start_menu, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * menu_title = lv_label_create(start_menu);
    lv_label_set_text(menu_title, "EpicilusOS 1.0");
    lv_obj_set_style_text_color(menu_title, lv_color_hex(0x00E676), 0);
    lv_obj_align(menu_title, LV_ALIGN_TOP_LEFT, 12, 12);

    // Start menusu ogeleri
    lv_obj_t * menu_item_files = lv_btn_create(start_menu);
    lv_obj_set_size(menu_item_files, 200, 40);
    lv_obj_align(menu_item_files, LV_ALIGN_TOP_LEFT, 20, 45);
    lv_obj_set_style_bg_color(menu_item_files, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_radius(menu_item_files, 8, 0);
    lv_obj_t * menu_label_files = lv_label_create(menu_item_files);
    lv_label_set_text(menu_label_files, "Dosya Yoneticisi");
    lv_obj_center(menu_label_files);

    lv_obj_t * menu_item_settings = lv_btn_create(start_menu);
    lv_obj_set_size(menu_item_settings, 200, 40);
    lv_obj_align(menu_item_settings, LV_ALIGN_TOP_LEFT, 20, 90);
    lv_obj_set_style_bg_color(menu_item_settings, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_radius(menu_item_settings, 8, 0);
    lv_obj_t * menu_label_settings = lv_label_create(menu_item_settings);
    lv_label_set_text(menu_label_settings, "Ayarlar");
    lv_obj_center(menu_label_settings);
    lv_obj_add_event_cb(menu_item_settings, settings_toggle, LV_EVENT_CLICKED, NULL);

    lv_obj_t * menu_item_shutdown = lv_btn_create(start_menu);
    lv_obj_set_size(menu_item_shutdown, 200, 40);
    lv_obj_align(menu_item_shutdown, LV_ALIGN_TOP_LEFT, 20, 135);
    lv_obj_set_style_bg_color(menu_item_shutdown, lv_color_hex(0x2A2A2A), 0);
    lv_obj_set_style_radius(menu_item_shutdown, 8, 0);
    lv_obj_t * menu_label_shutdown = lv_label_create(menu_item_shutdown);
    lv_label_set_text(menu_label_shutdown, "Kapat");
    lv_obj_center(menu_label_shutdown);


    // --- 3. ANA GÖREV ÇUBUĞU KAPSÜLÜ ---
    taskbar_capsule = lv_obj_create(lv_scr_act());
    lv_obj_set_size(taskbar_capsule, 420, 56);
    lv_obj_align(taskbar_capsule, LV_ALIGN_BOTTOM_MID, 0, -12);
    
    lv_obj_set_style_radius(taskbar_capsule, 28, 0);
    lv_obj_set_style_bg_color(taskbar_capsule, lv_color_hex(0x121212), 0);
    lv_obj_set_style_bg_opa(taskbar_capsule, 200, 0);
    lv_obj_set_style_border_color(taskbar_capsule, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_opa(taskbar_capsule, 30, 0);
    lv_obj_set_style_border_width(taskbar_capsule, 1, 0);
    lv_obj_clear_flag(taskbar_capsule, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_layout(taskbar_capsule, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(taskbar_capsule, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(taskbar_capsule, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(taskbar_capsule, 12, 0);

    // Sol Kısım (Başlat Tuşu ve Dosya Yöneticisi)
    lv_obj_t * left_area = lv_obj_create(taskbar_capsule);
    lv_obj_set_size(left_area, 100, 40);
    lv_obj_set_style_bg_opa(left_area, 0, 0);
    lv_obj_set_style_border_width(left_area, 0, 0);
    lv_obj_clear_flag(left_area, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(left_area, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(left_area, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(left_area, 8, 0);

    // Başlat Tuşu
    lv_obj_t * start_btn = lv_btn_create(left_area);
    lv_obj_set_size(start_btn, 36, 36);
    lv_obj_set_style_radius(start_btn, 18, 0);
    lv_obj_set_style_bg_color(start_btn, lv_color_hex(0x1F1F1F), 0);
    lv_obj_set_style_border_color(start_btn, lv_color_hex(0x3A3A3A), 0);
    lv_obj_set_style_border_width(start_btn, 1, 0);
    lv_obj_add_event_cb(start_btn, start_btn_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * start_label = lv_label_create(start_btn);
    lv_label_set_text(start_label, "N");
    lv_obj_set_style_text_color(start_label, lv_color_hex(0x00E676), 0);
    lv_obj_center(start_label);

    // Çizilmiş File Explorer İkonu (Tetikleyicisi ile birlikte)
    create_custom_folder_icon(left_area);

    // Sağ Kısım (Batarya Göstergesi)
    lv_obj_t * right_tray = lv_obj_create(taskbar_capsule);
    lv_obj_set_size(right_tray, 90, 40);
    lv_obj_set_style_bg_opa(right_tray, 0, 0);
    lv_obj_set_style_border_width(right_tray, 0, 0);
    lv_obj_clear_flag(right_tray, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(right_tray, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(right_tray, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(right_tray, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(right_tray, 6, 0);

    bat_bar = lv_bar_create(right_tray);
    lv_obj_set_size(bat_bar, 32, 12);
    lv_bar_set_range(bat_bar, 0, 100);
    lv_bar_set_value(bat_bar, get_battery_level(), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bat_bar, lv_color_hex(0x00E676), LV_PART_INDICATOR);

    bat_label = lv_label_create(right_tray);
    lv_obj_set_style_text_color(bat_label, lv_color_hex(0xCCCCCC), 0);
    
    char buf[8];
    uint8_t level = get_battery_level();
    snprintf(buf, sizeof(buf), "%u%%", level); // Düzeltme için anlık değer
    lv_label_set_text(bat_label, buf);
}

void taskbar_update(void) {
    uint8_t level = get_battery_level();
    lv_bar_set_value(bat_bar, level, LV_ANIM_ON);
    
    char buf[8];
    snprintf(buf, sizeof(buf), "%u%%", level);
    lv_label_set_text(bat_label, buf);
}

