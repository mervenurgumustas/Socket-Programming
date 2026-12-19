# Socket Stok Takip Sistemi

[![Build](https://github.com/mervenurgumustas/Socket-Programming/actions/workflows/build.yml/badge.svg)](https://github.com/mervenurgumustas/Socket-Programming/actions/workflows/build.yml)

C dilinde, **Winsock2** kullanılarak yazılmış basit bir **TCP istemci–sunucu** uygulaması. Sunucu bir pastanenin ürün stoklarını tutar; istemciler menüden stok sorgular ve satış yapar. Sunucu birden fazla istemciye aynı anda hizmet verir.

## Özellikler

- TCP soket üzerinden istemci–sunucu iletişimi (port `8080`)
- **Çoklu istemci:** her bağlantı ayrı bir thread'de işlenir, istemciler birbirini beklemez
- **Stok satışı:** satışlar ortak stoktan düşülür; stok bir kilitle (critical section) korunduğu için aynı anda yapılan satışlar stoğu tutarsız hâle getiremez ve stok asla eksiye düşmez
- Satır tabanlı (`\n` ile ayrılan) metin protokolü; `telnet` veya `ncat` ile de denenebilir
- Sunucu kaydında her istemci numarası ve adresiyle görünür (`[#3] SATIŞ: 2 adet Kek, kalan 58`)
- Türkçe karakter desteği (konsol UTF-8 moduna alınır)

## Proje Yapısı

```
.
├── server.c      # Stokları tutan, çoklu istemciye hizmet veren sunucu
├── client.c      # Menü üzerinden sorgu ve satış yapan istemci
├── README.md
└── .github/
    └── workflows/
        └── build.yml   # GitHub Actions ile otomatik derleme
```

## Kurulum

### Gereksinimler

- Windows işletim sistemi (Winsock2 API kullanılır)
- Bir C derleyicisi:
  - [MinGW-w64](https://www.mingw-w64.org/) (GCC), **veya**
  - Microsoft Visual C++ (MSVC, Visual Studio ile gelir)
- Depoyu klonlamak için [Git](https://git-scm.com/) (isteğe bağlı)

### 1. Depoyu indirin

```bash
git clone https://github.com/mervenurgumustas/Socket-Programming.git
cd Socket-Programming
```

Git kullanmıyorsanız GitHub sayfasındaki **Code → Download ZIP** ile indirip arşivi açın.

### 2. Derleyiciyi kurun

Bilgisayarınızda zaten GCC veya MSVC varsa bu adımı atlayın. Kontrol etmek için:

```bash
gcc --version
```

GCC yoksa önerilen yol [MSYS2](https://www.msys2.org/) üzerinden kurmaktır:

1. MSYS2'yi kurun ve **MSYS2 UCRT64** terminalini açın.
2. GCC'yi yükleyin:

   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   ```

3. `C:\msys64\ucrt64\bin` klasörünü Windows `PATH` ortam değişkenine ekleyin, ardından terminali yeniden açıp `gcc --version` ile doğrulayın.

### Alternatif: Hazır derlenmiş dosyaları indirin

Derleme yapmak istemiyorsanız, her `main` gönderiminde GitHub Actions'ın ürettiği `.exe` dosyalarını indirebilirsiniz:

1. Deponun **Actions** sekmesine gidin ve en son başarılı **Build** çalıştırmasını açın.
2. Sayfanın altındaki **Artifacts** bölümünden `socket-stok-takip` dosyasını indirin (GitHub hesabıyla giriş gerekir).
3. ZIP'i açın; içinden `server.exe` ve `client.exe` çıkar. Doğrudan [Kullanım](#kullanım) adımına geçebilirsiniz.

> Artifact'ler GitHub tarafından varsayılan olarak 90 gün saklanır.

## Derleme

### GCC (MinGW)

```bash
gcc server.c -o server.exe -lws2_32
gcc client.c -o client.exe -lws2_32
```

### MSVC (Developer Command Prompt)

```bat
cl server.c
cl client.c
```

> MSVC'de `#pragma comment(lib, "ws2_32.lib")` satırı kütüphaneyi otomatik bağlar. GCC'de `-lws2_32` parametresi gereklidir.

## Kullanım

1. Bir terminal açın ve sunucuyu başlatın:

   ```bash
   server.exe
   ```

   Sunucu `Bağlantılar bekleniyor...` yazdığında hazırdır. Bu pencereyi açık bırakın.

2. **Ayrı bir terminalde** istemciyi başlatın:

   ```bash
   client.exe
   ```

   Bağlantı kurulunca `Sunucuya bağlanıldı (127.0.0.1:8080).` mesajı ve menü görünür. Çoklu istemciyi denemek için birkaç terminalde daha `client.exe` açabilirsiniz.

3. İstemci menüsünden bir numara girip Enter'a basın:

   ```
   MENÜ:
   1. Kek stok
   2. Meyve suyu stok
   3. Poğaça stok
   4. Börek stok
   5. Yaş pasta stok
   6. Tüm stokları listele
   7. Ürün sat
   0. Çıkış
   Seçiminizi yapın: 1
   Sunucudan gelen yanıt: Kek stoğu: 60
   ```

   Satış için **7**'yi seçin, ardından ürün numarasını ve adedi girin:

   ```
   Seçiminizi yapın: 7
   Hangi ürün satılacak?
   ...
   Ürün: 1
   Adet: 3
   Sunucudan gelen yanıt: Satış başarılı: 3 adet Kek satıldı. Kalan stok: 57
   ```

   Stoktan fazla satış istenirse sunucu `HATA: Yetersiz stok...` yanıtı verir ve stok değişmez. Menü her yanıttan sonra tekrar gösterilir.

4. İşiniz bitince **0** ile istemciden çıkın. Sunucu çalışmaya devam eder ve yeni bir istemci bağlantısı bekler. Sunucuyu kapatmak için kendi penceresinde `Ctrl+C` tuşlarına basın.

> PowerShell'de programları `.\server.exe` ve `.\client.exe` şeklinde başlatmanız gerekir.

### Sorun Giderme

| Belirti | Olası neden ve çözüm |
|---------|----------------------|
| İstemcide `Bağlantı başarısız. Hata Kodu: 10061` | Sunucu çalışmıyor. Önce `server.exe`'yi başlatın. |
| Sunucuda `Bind başarısız. Hata Kodu: 10048` | 8080 portu başka bir program tarafından kullanılıyor ya da sunucu zaten açık. Diğer örneği kapatın. |
| `gcc` komutu bulunamıyor | Derleyici kurulu değil veya `PATH`'e eklenmemiş. [Kurulum](#2-derleyiciyi-kurun) adımına bakın. |
| Türkçe karakterler bozuk görünüyor | Windows Terminal veya güncel bir konsol kullanın; eski `cmd` yazı tipleri UTF-8 karakterleri gösteremeyebilir. |

> İstemci varsayılan olarak `127.0.0.1` adresine bağlanır. Farklı bir makinedeki sunucuya bağlanmak için IP adresini parametre olarak verin: `client.exe 192.168.1.20`. Windows Güvenlik Duvarı'nın 8080 portuna izin vermesi gerekebilir.

## Protokol

Her istek ve her yanıt tek satırdır ve `\n` ile biter (`\r\n` de kabul edilir). Komutlar büyük/küçük harf duyarsızdır. Hata yanıtları `HATA:` ile başlar.

| Komut                  | Açıklama                       | Örnek yanıt |
|------------------------|--------------------------------|-------------|
| `<URUN>`               | Ürünün stoğunu sorgular        | `Kek stoğu: 60` |
| `LISTE`                | Tüm stokları listeler          | `Kek: 60 \| Meyve suyu: 65 \| Poğaça: 40 \| Börek: 30 \| Yaş pasta: 12` |
| `SAT <URUN> <ADET>`    | Stoktan satış yapar            | `Satış başarılı: 3 adet Kek satıldı. Kalan stok: 57` |
| `EXIT`                 | Bağlantıyı sonlandırır         | — |

Ürün kodları: `KEK`, `MEYVE_SUYU`, `POGACA`, `BOREK`, `YAS_PASTA`.

Olası hata yanıtları: `HATA: Yetersiz stok...`, `HATA: Bilinmeyen ürün...`, `HATA: Geçersiz adet...`, `HATA: Kullanım: SAT <URUN> <ADET>`, `HATA: Bilinmeyen istek...`.

Başlangıç stokları `server.c` içindeki `urunler` tablosunda tanımlıdır.

## Sınırlamalar

- Stoklar bellekte tutulur; sunucu kapanınca başlangıç değerlerine döner.
- Stok ekleme (tedarik) komutu yoktur, yalnızca satış yapılabilir.
- Her istemci için bir thread açılır; çok sayıda eşzamanlı bağlantı için thread havuzu veya `select()`/IOCP daha uygun olur.
- Yalnızca Windows'ta çalışır.

## Lisans

Bu proje [MIT Lisansı](LICENSE) ile lisanslanmıştır.
