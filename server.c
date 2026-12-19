#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <winsock2.h>
#include <windows.h>
#include <process.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdarg.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 1024
#define RESPONSE_SIZE 512

typedef struct {
    const char *kod;   /* Protokolde kullanılan ad, örn. "KEK" */
    const char *ad;    /* Kullanıcıya gösterilen ad */
    int stok;
} Urun;

static Urun urunler[] = {
    {"KEK",        "Kek",        60},
    {"MEYVE_SUYU", "Meyve suyu", 65},
    {"POGACA",     "Poğaça",     40},
    {"BOREK",      "Börek",      30},
    {"YAS_PASTA",  "Yaş pasta",  12},
};
#define URUN_SAYISI ((int)(sizeof(urunler) / sizeof(urunler[0])))

/* Stok tablosunu korur: aynı anda gelen satışlar birbirini ezmesin. */
static CRITICAL_SECTION stok_kilidi;
/* Konsol çıktısını korur: farklı thread'lerin satırları birbirine karışmasın. */
static CRITICAL_SECTION log_kilidi;

static volatile LONG aktif_istemci = 0;
static volatile LONG istemci_sayaci = 0;

typedef struct {
    SOCKET soket;
    long id;
    char adres[64];
} IstemciBilgisi;

static void log_yaz(const char *format, ...) {
    va_list args;
    EnterCriticalSection(&log_kilidi);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
    fflush(stdout);
    LeaveCriticalSection(&log_kilidi);
}

static void initialize_winsock(void) {
    WSADATA wsa;
    printf("Winsock başlatılıyor...\n");
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Winsock başlatılamadı. Hata Kodu: %d\n", WSAGetLastError());
        exit(EXIT_FAILURE);
    }
    printf("Winsock başlatıldı.\n");
}

static Urun *urun_bul(const char *kod) {
    for (int i = 0; i < URUN_SAYISI; i++) {
        if (strcmp(urunler[i].kod, kod) == 0) {
            return &urunler[i];
        }
    }
    return NULL;
}

/* Tüm veriyi gönderir; send() bir seferde her şeyi yollamayabilir. */
static int send_all(SOCKET s, const char *veri, int uzunluk) {
    while (uzunluk > 0) {
        int gonderilen = send(s, veri, uzunluk, 0);
        if (gonderilen == SOCKET_ERROR) {
            return -1;
        }
        veri += gonderilen;
        uzunluk -= gonderilen;
    }
    return 0;
}

static int yanit_gonder(SOCKET s, const char *yanit) {
    if (send_all(s, yanit, (int)strlen(yanit)) != 0) {
        return -1;
    }
    return send_all(s, "\n", 1);
}

/*
 * Tek bir komut satırını işler ve yanıtı doldurur.
 * Bağlantı kapatılmalıysa 1, aksi halde 0 döner.
 */
static int komut_isle(const IstemciBilgisi *istemci, char *satir, char *yanit, size_t yanit_boyu) {
    char *komut, *urun_kodu, *adet_str, *fazla, *son;
    Urun *urun;

    for (char *p = satir; *p; p++) {
        *p = (char)toupper((unsigned char)*p);
    }

    komut = strtok(satir, " \t");
    if (komut == NULL) {
        snprintf(yanit, yanit_boyu, "HATA: Boş istek");
        return 0;
    }

    if (strcmp(komut, "EXIT") == 0) {
        return 1;
    }

    if (strcmp(komut, "LISTE") == 0) {
        size_t kullanilan = 0;
        yanit[0] = '\0';
        EnterCriticalSection(&stok_kilidi);
        for (int i = 0; i < URUN_SAYISI; i++) {
            int n = snprintf(yanit + kullanilan, yanit_boyu - kullanilan, "%s%s: %d",
                             i == 0 ? "" : " | ", urunler[i].ad, urunler[i].stok);
            if (n < 0 || (size_t)n >= yanit_boyu - kullanilan) {
                break;
            }
            kullanilan += (size_t)n;
        }
        LeaveCriticalSection(&stok_kilidi);
        return 0;
    }

    if (strcmp(komut, "SAT") == 0) {
        long adet;
        urun_kodu = strtok(NULL, " \t");
        adet_str = strtok(NULL, " \t");
        fazla = strtok(NULL, " \t");
        if (urun_kodu == NULL || adet_str == NULL || fazla != NULL) {
            snprintf(yanit, yanit_boyu, "HATA: Kullanım: SAT <URUN> <ADET>");
            return 0;
        }
        urun = urun_bul(urun_kodu);
        if (urun == NULL) {
            snprintf(yanit, yanit_boyu, "HATA: Bilinmeyen ürün: %s", urun_kodu);
            return 0;
        }
        adet = strtol(adet_str, &son, 10);
        if (*son != '\0' || adet <= 0 || adet > 100000) {
            snprintf(yanit, yanit_boyu, "HATA: Geçersiz adet: %s", adet_str);
            return 0;
        }

        EnterCriticalSection(&stok_kilidi);
        if (urun->stok >= adet) {
            urun->stok -= (int)adet;
            snprintf(yanit, yanit_boyu, "Satış başarılı: %ld adet %s satıldı. Kalan stok: %d",
                     adet, urun->ad, urun->stok);
            log_yaz("[#%ld] SATIŞ: %ld adet %s, kalan %d", istemci->id, adet, urun->ad, urun->stok);
        } else {
            snprintf(yanit, yanit_boyu, "HATA: Yetersiz stok. %s stoğu: %d, istenen: %ld",
                     urun->ad, urun->stok, adet);
        }
        LeaveCriticalSection(&stok_kilidi);
        return 0;
    }

    /* Tek kelimelik ürün kodu: stok sorgusu (eski protokolle uyumlu). */
    urun = urun_bul(komut);
    if (urun != NULL && strtok(NULL, " \t") == NULL) {
        int stok;
        EnterCriticalSection(&stok_kilidi);
        stok = urun->stok;
        LeaveCriticalSection(&stok_kilidi);
        snprintf(yanit, yanit_boyu, "%s stoğu: %d", urun->ad, stok);
        return 0;
    }

    snprintf(yanit, yanit_boyu, "HATA: Bilinmeyen istek: %s", komut);
    return 0;
}

static unsigned __stdcall istemci_thread(void *arg) {
    IstemciBilgisi *istemci = (IstemciBilgisi *)arg;
    char buffer[BUFFER_SIZE];
    char yanit[RESPONSE_SIZE];
    int dolu = 0;
    int recv_size;
    int kapat = 0;

    log_yaz("[#%ld] Bağlandı: %s (aktif istemci: %ld)", istemci->id, istemci->adres,
            InterlockedIncrement(&aktif_istemci));

    while (!kapat && (recv_size = recv(istemci->soket, buffer + dolu, BUFFER_SIZE - 1 - dolu, 0)) > 0) {
        char *satir_basi = buffer;
        char *satir_sonu;

        dolu += recv_size;
        buffer[dolu] = '\0';

        /* Tamponda biriken her tam satırı ayrı bir komut olarak işle. */
        while (!kapat && (satir_sonu = strchr(satir_basi, '\n')) != NULL) {
            *satir_sonu = '\0';
            if (satir_sonu > satir_basi && satir_sonu[-1] == '\r') {
                satir_sonu[-1] = '\0';
            }
            log_yaz("[#%ld] İstek: %s", istemci->id, satir_basi);

            if (komut_isle(istemci, satir_basi, yanit, sizeof(yanit))) {
                log_yaz("[#%ld] İstemci çıkış yaptı.", istemci->id);
                kapat = 1;
            } else if (yanit_gonder(istemci->soket, yanit) != 0) {
                log_yaz("[#%ld] Gönderme hatası. Hata Kodu: %d", istemci->id, WSAGetLastError());
                kapat = 1;
            }
            satir_basi = satir_sonu + 1;
        }

        /* İşlenmemiş kısmı tamponun başına taşı. */
        dolu = (int)strlen(satir_basi);
        memmove(buffer, satir_basi, (size_t)dolu + 1);

        if (dolu >= BUFFER_SIZE - 1) {
            yanit_gonder(istemci->soket, "HATA: İstek çok uzun");
            dolu = 0;
        }
    }

    if (!kapat) {
        if (recv_size == 0) {
            log_yaz("[#%ld] İstemci bağlantıyı kapattı.", istemci->id);
        } else {
            log_yaz("[#%ld] recv hatası. Hata Kodu: %d", istemci->id, WSAGetLastError());
        }
    }

    closesocket(istemci->soket);
    log_yaz("[#%ld] Bağlantı sonlandı (aktif istemci: %ld)", istemci->id,
            InterlockedDecrement(&aktif_istemci));
    free(istemci);
    return 0;
}

int main(void) {
    SOCKET server_socket, client_socket;
    struct sockaddr_in server, client;
    int client_len;

    SetConsoleOutputCP(CP_UTF8);
    InitializeCriticalSection(&stok_kilidi);
    InitializeCriticalSection(&log_kilidi);
    initialize_winsock();

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        printf("Socket oluşturulamadı. Hata Kodu: %d\n", WSAGetLastError());
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Socket oluşturuldu.\n");

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        printf("Bind başarısız. Hata Kodu: %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Bind başarılı.\n");

    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        printf("Listen başarısız. Hata Kodu: %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        exit(EXIT_FAILURE);
    }

    printf("=== STOK TAKIP SISTEMI ===\n");
    printf("Port %d dinleniyor. Bağlantılar bekleniyor...\n", PORT);
    printf("Komutlar: <URUN>, LISTE, SAT <URUN> <ADET>, EXIT\n");
    printf("Kapatmak için Ctrl+C.\n");
    printf("==========================\n");
    fflush(stdout);

    while (1) {
        IstemciBilgisi *istemci;
        uintptr_t thread;

        client_len = sizeof(client);
        client_socket = accept(server_socket, (struct sockaddr *)&client, &client_len);
        if (client_socket == INVALID_SOCKET) {
            log_yaz("Bağlantı kabul edilemedi. Hata Kodu: %d", WSAGetLastError());
            continue;
        }

        istemci = (IstemciBilgisi *)malloc(sizeof(*istemci));
        if (istemci == NULL) {
            log_yaz("Bellek ayrılamadı, bağlantı reddedildi.");
            closesocket(client_socket);
            continue;
        }
        istemci->soket = client_socket;
        istemci->id = InterlockedIncrement(&istemci_sayaci);
        snprintf(istemci->adres, sizeof(istemci->adres), "%s:%d",
                 inet_ntoa(client.sin_addr), ntohs(client.sin_port));

        thread = _beginthreadex(NULL, 0, istemci_thread, istemci, 0, NULL);
        if (thread == 0) {
            log_yaz("Thread oluşturulamadı, bağlantı reddedildi.");
            closesocket(client_socket);
            free(istemci);
            continue;
        }
        CloseHandle((HANDLE)thread); /* Thread'i beklemiyoruz; kendi işini bitirip kapanacak. */
    }

    closesocket(server_socket);
    DeleteCriticalSection(&stok_kilidi);
    DeleteCriticalSection(&log_kilidi);
    WSACleanup();
    return 0;
}
