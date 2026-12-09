#include <stdint.h>

extern int epfs_dosya_var_mi(const char* ad);
extern void kurulum_ekranini_ac(void);
extern void aether_gui_desktop_baslat(void);

void setup_kontrol_et(void)
{
    if (epfs_dosya_var_mi("setup.cfg") == 1) 
    {
        aether_gui_desktop_baslat();
    } 
    else 
    {
        kurulum_ekranini_ac();
    }
}

