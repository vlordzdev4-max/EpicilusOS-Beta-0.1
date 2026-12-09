;-----------------------------------------------------------------------------
; x86_64 Control Register (CR0) ve Mod İşlemleri
;-----------------------------------------------------------------------------

; --- Way 1: CR0 yazma ve okuma (64-bit register) ---
; write:
mov rax, cr0          ; CR0'nun mevcut değerini RAX'a yükle
or  rax, 0x80000001   ; PE (bit 0) + PG (bit 31) etkinleştir
mov cr0, rax          ; CR0'ya geri yaz

; read:
mov rax, cr0          ; CR0 değerini RAX'a oku

;-----------------------------------------------------------------------------

; --- Way 2: LMSW / SMSW (Machine Status Word, 16-bit) ---
; write:
lmsw ax               ; 16-bit MSW'ye değer yükle (Protection Enable vb.)

; read:
smsw ax               ; MSW değerini AX'e aktar

