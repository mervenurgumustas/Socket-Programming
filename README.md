# Socket Stok Takip Sistemi

[![Build](https://github.com/mervenurgumustas/Socket-Programming/actions/workflows/build.yml/badge.svg)](https://github.com/mervenurgumustas/Socket-Programming/actions/workflows/build.yml)

C dilinde, **Winsock2** kullanılarak yazılmış basit bir **TCP istemci–sunucu** uygulaması. Sunucu bir pastanenin ürün stoklarını tutar; istemci menüden ürün seçerek stok bilgisini sunucudan sorgular.

## Özellikler

- TCP soket üzerinden istemci–sunucu iletişimi (port `8080`)
- Metin tabanlı basit istek/yanıt protokolü
- Sunucu, bir istemci ayrıldıktan sonra yeni bağlantıları kabul etmeye devam eder
- Türkçe karakter desteği (konsol UTF-8 moduna alınır)

## Proje Yapısı

```
.
├── server.c      # Stokları tutan ve istekleri yanıtlayan sunucu
├── client.c      # Menü üzerinden sorgu gönderen istemci
├── README.md
└── .github/
    └── workflows/
        └── build.yml   # GitHub Actions ile otomatik derleme
```

## Gereksinimler

- Windows işletim sistemi (Winsock2 API kullanılır)
- Bir C derleyicisi:
  - [MinGW-w64](https://www.mingw-w64.org/) (GCC), **veya**
  - Microsoft Visual C++ (MSVC, Visual Studio ile gelir)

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

## Çalıştırma

1. Önce sunucuyu başlatın:

   ```bash
   server.exe
   ```

2. Ayrı bir terminalde istemciyi başlatın:

   ```bash
   client.exe
   ```

3. İstemci menüsünden bir seçim yapın:

   ```
   MENÜ:
   1. Kek stok
   2. Meyve suyu stok
   3. Poğaça stok
   4. Börek stok
   5. Yaş pasta stok
   6. Çıkış
   Seçiminizi yapın: 1
   Sunucudan gelen yanıt: Kek stoğu: 60
   ```

> İstemci varsayılan olarak `127.0.0.1` adresine bağlanır. Farklı bir makinedeki sunucuya bağlanmak için `client.c` içindeki `inet_addr("127.0.0.1")` değerini değiştirin. Windows Güvenlik Duvarı'nın 8080 portuna izin vermesi gerekebilir.

## Protokol

İstemci sunucuya düz metin komutlar gönderir, sunucu metin yanıt döner.

| Komut        | Açıklama                    | Örnek yanıt              |
|--------------|-----------------------------|--------------------------|
| `KEK`        | Kek stoğu                   | `Kek stoğu: 60`          |
| `POGACA`     | Poğaça stoğu                | `Poğaça stoğu: 40`       |
| `BOREK`      | Börek stoğu                 | `Börek stoğu: 30`        |
| `MEYVE_SUYU` | Meyve suyu stoğu            | `Meyve suyu stoğu: 65`   |
| `YAS_PASTA`  | Yaş pasta stoğu             | `Yaş pasta stoğu: 12`    |
| `EXIT`       | Bağlantıyı sonlandırır      | —                        |
| *diğer*      | Tanımsız komut              | `Bilinmeyen istek: ...`  |

Stok değerleri `server.c` içinde sabit olarak tanımlıdır.

## Sınırlamalar

- Sunucu aynı anda yalnızca **bir** istemciye hizmet verir (çoklu iş parçacığı yok).
- Stoklar yalnızca okunur; ekleme/azaltma işlemi yoktur ve veriler kalıcı değildir.
- Yalnızca Windows'ta çalışır.

## Lisans

Bu proje [MIT Lisansı](LICENSE) ile lisanslanmıştır.
