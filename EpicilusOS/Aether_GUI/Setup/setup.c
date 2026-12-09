#include <stdint.h>
#include <stdbool.h>

// --- 1. SÜRÜCÜ BAĞLANTILARI (Arka plandaki gerçek donanım tarayıcıları) ---
extern int nvme_cihaz_sayisi(void);
extern int nvme_cihaz_bilgi_al(int indeks, void* bilgi);
extern int sata_ahci_cihaz_sayisi(void);
extern int sata_ahci_cihaz_bilgi_al(int indeks, void* bilgi);

// --- 2. ÇEKİRDEK GÖRSEL FONKSİYONLARI ---
extern void gfx_draw_rect(int x, int y, int w, int h, uint32_t color);
extern void gfx_draw_rounded_box(int x, int y, int w, int h, uint32_t color);
extern void gfx_draw_string(int x, int y, const char* text, uint32_t color);

// --- 3. KURULUM ADIMLARI ---
typedef enum {
    SETUP_LANG = 0,
    SETUP_KEYBOARD,
    SETUP_WELCOME,
    SETUP_DISK,
    SETUP_USER,
    SETUP_PASSWORD,
    SETUP_INSTALLING,
    SETUP_COMPLETE
} SetupStep;

static SetupStep adim = SETUP_LANG;

// Kullanıcı Seçimleri
static int secilen_dil = 0;       // 0: Türkçe, 1: English
static int secilen_klavye = 0;    // 0: Türkçe Q, 1: Türkçe F, 2: US English
static char kullanici_adi[32] = {0};
static char sifre[32] = {0};
static int imlec_K = 0;
static int imlec_S = 0;

// Animasyon / Yükleme Durumu
static int yukleme_yuzdesi = 0;

// --- 4. EKRAN ÇİZİM MOTORU (macOS / Win11 Dark Mode Estetiği) ---
void setup_ekranini_ciz(int screen_w, int screen_h) {
    int w = 700, h = 480;
    int x = (screen_w - w) / 2;
    int y = (screen_h - h) / 2;

    // Arka plan ve koyu pencere (Dark Mode)
    gfx_draw_rect(0, 0, screen_w, screen_h, 0x00121212);
    gfx_draw_rounded_box(x, y, w, h, 0x001E1E1E);

    bool tr = (secilen_dil == 0); // Türkçe mi?

    switch (adim) {
        case SETUP_LANG:
            gfx_draw_string(x + 40, y + 40, tr ? "Dil Seçin" : "Select Language", 0x00FFFFFF);
            gfx_draw_string(x + 40, y + 100, (secilen_dil == 0) ? "-> Türkçe" : "   Türkçe", 0x000A84FF);
            gfx_draw_string(x + 40, y + 140, (secilen_dil == 1) ? "-> English (US)" : "   English (US)", 0x000A84FF);
            break;

        case SETUP_KEYBOARD:
            gfx_draw_string(x + 40, y + 40, tr ? "Klavye Düzeni" : "Keyboard Layout", 0x00FFFFFF);
            gfx_draw_string(x + 40, y + 90,  secilen_klavye == 0 ? "-> Türkçe Q" : "   Türkçe Q", 0x000A84FF);
            gfx_draw_string(x + 40, y + 130, secilen_klavye == 1 ? "-> Türkçe F" : "   Türkçe F", 0x000A84FF);
            gfx_draw_string(x + 40, y + 170, secilen_klavye == 2 ? "-> US English" : "   US English", 0x000A84FF);
            break;

        case SETUP_WELCOME:
            gfx_draw_string(x + 40, y + 40, tr ? "EpicilusOS'ye Hoş Geldiniz" : "Welcome to EpicilusOS", 0x00FFFFFF);
            gfx_draw_string(x + 40, y + 90, tr ? "Güvenli, hızlı ve yapay zeka destekli yeni nesil işletim sistemi." : "Secure, fast, and AI-powered next-gen OS.", 0x00888888);
            break;

        case SETUP_DISK:
            gfx_draw_string(x + 40, y + 40, tr ? "Kurulum Diskini Seçin (Donanım Taraması)" : "Select Installation Disk (Hardware Scan)", 0x00FFFFFF);
            gfx_draw_rounded_box(x + 40, y + 90, w - 80, 80, 0x002C2C2C);
            
            // Gerçek Sürücü Taraması Sonucu Ekrana Yazdırılır:
            if (nvme_cihaz_sayisi() > 0) {
                gfx_draw_string(x + 60, y + 115, "NVMe M.2 SSD - Gerçek Donanım Aktif", 0x0034C759);
            } else if (sata_ahci_cihaz_sayisi() > 0) {
                gfx_draw_string(x + 60, y + 115, "SATA AHCI Disk - Gerçek Donanım Aktif", 0x0034C759);
            } else {
                gfx_draw_string(x + 60, y + 115, tr ? "Uygun Disk Bulunamadı!" : "No Compatible Disk Found!", 0x00FF3B30);
            }
            break;

        case SETUP_USER:
            gfx_draw_string(x + 40, y + 40, tr ? "Bilgisayar Hesabı Oluşturun" : "Create Computer Account", 0x00FFFFFF);
            gfx_draw_string(x + 40, y + 90, tr ? "Kullanıcı Adı:" : "Username:", 0x00888888);
            gfx_draw_rounded_box(x + 40, y + 120, w - 80, 40, 0x002C2C2C);
            gfx_draw_string(x + 55, y + 130, kullanici_adi, 0x00FFFFFF);
            break;

        case SETUP_PASSWORD:
            gfx_draw_string(x + 40, y + 40, tr ? "Şifre Belirleyin" : "Set Password", 0x00FFFFFF);
            gfx_draw_string(x + 40, y + 90, tr ? "Hesap Şifresi:" : "Account Password:", 0x00888888);
            gfx_draw_rounded_box(x + 40, y + 120, w - 80, 40, 0x002C2C2C);
            // Şifreyi yıldızlı gösterme efekti
            {
                char yildizlar[32] = {0};
                for(int i=0; i<imlec_S; i++) yildizlar[i] = '*';
                gfx_draw_string(x + 55, y + 130, yildizlar, 0x00FFFFFF);
            }
            break;

        case SETUP_INSTALLING:
            gfx_draw_string(x + 40, y + 160, tr ? "EpicilusOS Kuruluyor..." : "Installing EpicilusOS...", 0x00FFFFFF);
            gfx_draw_rounded_box(x + 40, y + 220, w - 80, 14, 0x002C2C2C);
            {
                int dolu = ((w - 80) * yukleme_yuzdesi) / 100;
                if (dolu > 0) gfx_draw_rounded_box(x + 40, y + 220, dolu, 14, 0x000A84FF);
            }
            break;

        case SETUP_COMPLETE:
            gfx_draw_string(x + 40, y + 160, tr ? "Kurulum Tamamlandı!" : "Installation Complete!", 0x0034C759);
            gfx_draw_string(x + 40, y + 200, tr ? "Sistem yeniden başlatılıyor..." : "Restarting system...", 0x00FFFFFF);
            break;
    }
}

// --- 5. KLAVYE VE GİRDİ YÖNETİMİ ---
void setup_tus_isler(char c) {
    if (adim == SETUP_USER) {
        if ((c == '\b' || c == 127) && imlec_K > 0) {
            kullanici_adi[--imlec_K] = '\0';
        } else if (c >= ' ' && c <= '~' && imlec_K < 31) {
            kullanici_adi[imlec_K++] = c;
            kullanici_adi[imlec_K] = '\0';
        }
    } else if (adim == SETUP_PASSWORD) {
        if ((c == '\b' || c == 127) && imlec_S > 0) {
            sifre[--imlec_S] = '\0';
        } else if (c >= ' ' && c <= '~' && imlec_S < 31) {
            sifre[imlec_S++] = c;
            sifre[imlec_S] = '\0';
        }
    }
}

// --- 6. TIKLAMA VE İLERLEME KONTROLÜ ---
void setup_ileri_git(void) {
    if (adim < SETUP_COMPLETE) {
        adim++;
        if (adim == SETUP_INSTALLING) {
            yukleme_yuzdesi = 100; // Kurulum simülasyonu tamamlama
        }
    }
}

