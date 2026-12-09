#EpicilusOS 1.0 Beta 1 — IIOS (Integrated Intelligence Operating System)

⚠️ Yasal Uyarı ve Telif Hakkı (All Rights Reserved)

Bu depodaki kaynak kodlar ve dosyalar yalnızca halka açık olarak sergilenme, okunabilirlik ve inceleme (göz atma) amacıyla paylaşılmıştır. Kodların kısmen veya tamamen kopyalanması, indirilmesi, değiştirilmesi, türev çalışmalar oluşturulması, herhangi bir projede kullanılması veya "kendi eseri" gibi pazarlanması kesinlikle yasaktır. Uluslararası telif hakkı kanunları uyarınca tüm hakları saklıdır.

🚀 Proje Hakkında
EpicilusOS, NovaSystem Engineering tarafından geliştirilen IIOS (Integrated Intelligence Operating System) ürün kategorisinin ilk somut ve kurulabilir dağıtımıdır. Mevcut geleneksel işletim sistemlerinden farklı olarak, yapay zekâyı dışarıdan bir uygulama (Ring 3) olarak değil; sistem mimarisinin çekirdeğine entegre edilmiş dinamik bir yönetici katmanı olarak konumlandırır.

EpicilusOS, hiçbir ana akım işletim sistemine (Windows/Linux vb.) dayanmaz; tamamen bare-metal (çıplak donanım) üzerinde, kendi özel çekirdeği (Kernel) ve dosya sistemi (epfs) ile sıfırdan inşa edilmektedir.

🏛️ IIOS Dört Halka (Ring) Mimarisi
Sistem, geleneksel koruma halkalarını yapay zekâ entegrasyonuyla yeniden tanımlayan 4 katmanlı bir mimari kullanır:

Halka	Katman Adı	Temel İşlevi
Ring 0	Kernel (Çekirdek)	Donanım, bellek ve işlemci süreçlerinin düşük seviyeli yönetimi.
Ring 1	AI Layer (Yapay Zekâ Katmanı)	Sistem kararlarını yönlendiren ve AI iş yüklerini yöneten çekirdek üstü zekâ katmanı.
Ring 2	Drivers (Sürücüler)	Donanım ile AI/Çekirdek arasındaki iletişim köprüsü (GPU/NPU hızlandırıcı optimizasyonlu).
Ring 3	User Space (Kullanıcı Alanı)	Aether_GUI ve kullanıcı uygulamalarının izole ve güvenli çalıştığı alan.
💡 Temel Özellikler & Öne Çıkanlar
Yerel ve Çevrimdışı (Offline) AI: Harici bir internet bağlantısına ihtiyaç duymadan, cihaz üzerinde yerel olarak çalışan AI çıkarımı (inference).

AI-ENGINE-MANAGER: Devasa tek bir model yerine, görev odaklı küçük motorları (AI Engine) dinamik olarak yükleyip kaldıran (swapping) akıllı bellek yöneticisi.

Düşük Kaynak Tüketimi: Sadece o an ihtiyaç duyulan motorların RAM'e alınması sayesinde yüksek zekâ kapasitesi ile düşük bellek tüketimi dengesi.

Donanım Tarafsızlığı: x86_64 mimarisi öncelikli olmak üzere AMD, Intel ve modern hızlandırıcı birimleriyle uyumlu altyapı hedefi.

⚙️ Hedeflenen Sistem Gereksinimleri (Beta 1)
CPU: x86_64 mimarisi (1. nesil Intel Core veya AMD Ryzen ve üzeri)

RAM: Minimum 2 GB

Depolama: 32 GB (SATA veya NVMe M.2 SSD)

GPU: Temel Framebuffer desteği ve hedeflenen özel grafik kartı sürücüleri (Intel, Nvidia GT 500+, AMD RX 500+)

📂 Geliştirme Durumu
Kavramsal Mimari (Ring 0-3): Implemented / Prototype

Bare-Metal Kernel & epfs: Implemented / Development

AI-ENGINE-MANAGER: Research / Experimental

Kullanıcı Arayüzü (Aether_GUI): Prototype

📞 İletişim ve Bilgi
Geliştirici: NovaSystem Engineering (Founder Developer)

İletişim: vlordzdev4@gmail.com

Teşekkürler: Altyapı çalışmalarına katkılarından ötürü ggml-org/llama.cpp projesine teşekkür ederiz.


