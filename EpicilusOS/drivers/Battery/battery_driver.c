#include "battery_driver.h"

// ACPI Embedded Controller I/O Portları
#define EC_DATA_PORT    0x62
#define EC_SC_PORT      0x66

// EC Status Register Maskeleri
#define EC_STAT_OBF     0x01 // Output Buffer Full (Veri okunmaya hazır)
#define EC_STAT_IBF     0x02 // Input Buffer Full (Komut işleniyor)

// ACPI EC Komutları
#define EC_CMD_READ     0x80
#define EC_CMD_WRITE    0x81

// Donanım seviyesinde port okuma (Inline Assembly - x86/x64)
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// Donanım seviyesinde port yazma (Inline Assembly - x86/x64)
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

// EC Input Buffer'ın boşalmasını bekçi döngü ile bekleme
static void ec_wait_ibf(void) {
    int timeout = 100000;
    while ((inb(EC_SC_PORT) & EC_STAT_IBF) && timeout > 0) {
        timeout--;
    }
}

// EC Output Buffer'ın dolmasını (veri gelmesini) bekleme
static void ec_wait_obf(void) {
    int timeout = 100000;
    while (!(inb(EC_SC_PORT) & EC_STAT_OBF) && timeout > 0) {
        timeout--;
    }
}

// Embedded Controller bellek adresinden bir byte okuma
uint8_t ec_read(uint8_t address) {
    ec_wait_ibf();
    outb(EC_SC_PORT, EC_CMD_READ);
    
    ec_wait_ibf();
    outb(EC_DATA_PORT, address);
    
    ec_wait_obf();
    return inb(EC_DATA_PORT);
}

void battery_driver_init(void) {
    // Bare-metal başlangıçta özel bir sayaç veya EC kontrol doğrulaması eklenebilir.
}

// Batarya doluluk yüzdesini EC register haritasından çekme
uint8_t get_battery_level(void) {
    // Not: Laptop üreticilerine (OEM) göre EC içinde batarya yüzde 
    // adresleri değişebilir. Genellikle standart Smart Battery alanları 
    // veya üreticiye özel offset'ler kullanılır.
    uint8_t level = ec_read(0x33); // Örnek standart batarya kapasite offset'i
    
    if (level > 100) {
        // Okuma başarısız veya offset farklıysa güvenli sınır
        return 100;
    }
    return level;
}

// Şarj durum kontrolü
bool is_battery_charging(void) {
    uint8_t status = ec_read(0x34); // Örnek güç durumu register'ı
    return (status & 0x02) != 0;   // Şarj bit maskesi kontrolü
}

// Batarya anlık voltaj değerini okuma (mV)
uint16_t get_battery_voltage(void) {
    uint8_t low = ec_read(0x35);
    uint16_t high = ec_read(0x36);
    return (high << 8) | low;
}

