#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <winsock2.h>
#include <windows.h>
#include <string.h>
#include <stdlib.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 1024
#define DEFAULT_HOST "127.0.0.1"

static const char *urun_kodlari[] = {"KEK", "MEYVE_SUYU", "POGACA", "BOREK", "YAS_PASTA"};
static const char *urun_adlari[] = {"Kek", "Meyve suyu", "Poğaça", "Börek", "Yaş pasta"};
#define URUN_SAYISI 5

/* Sunucudan gelen ve henüz işlenmemiş baytlar. */
static char gelen[BUFFER_SIZE];
static int gelen_dolu = 0;

static void initialize_winsock(void) {
    WSADATA wsa;
    printf("Winsock başlatılıyor...\n");
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Winsock başlatılamadı. Hata Kodu: %d\n", WSAGetLastError());
        exit(EXIT_FAILURE);
    }
    printf("Winsock başlatıldı.\n");
}

static void menu_goster(void) {
    printf("\nMENÜ:\n");
    for (int i = 0; i < URUN_SAYISI; i++) {
        printf("%d. %s stok\n", i + 1, urun_adlari[i]);
    }
    printf("6. Tüm stokları listele\n");
    printf("7. Ürün sat\n");
    printf("0. Çıkış\n");
    printf("Seçiminizi yapın: ");
    fflush(stdout);
}

/*
 * Standart girişten bir tam sayı okur. Satırın geri kalanını atar.
 * Geçersiz girişte -1, giriş bittiğinde (EOF) -2 döner.
 */
static int sayi_oku(void) {
    char satir[64];
    char *son;
    long deger;

    if (fgets(satir, sizeof(satir), stdin) == NULL) {
        return -2;
    }
    if (strchr(satir, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    deger = strtol(satir, &son, 10);
    while (*son == ' ' || *son == '\t' || *son == '\r' || *son == '\n') {
        son++;
    }
    if (son == satir || *son != '\0' || deger < 0 || deger > 100000) {
        return -1;
    }
    return (int)deger;
}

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

/* Sunucudan '\n' ile biten tek bir satır okur. Bağlantı koptuysa -1 döner. */
static int satir_al(SOCKET s, char *cikti, size_t cikti_boyu) {
    char *satir_sonu;

    while ((satir_sonu = memchr(gelen, '\n', (size_t)gelen_dolu)) == NULL) {
        int n;
        if (gelen_dolu >= BUFFER_SIZE) {
            gelen_dolu = 0; /* Satır sonu olmayan aşırı uzun yanıt: at. */
        }
        n = recv(s, gelen + gelen_dolu, BUFFER_SIZE - gelen_dolu, 0);
        if (n <= 0) {
            return -1;
        }
        gelen_dolu += n;
    }

    {
        size_t uzunluk = (size_t)(satir_sonu - gelen);
        size_t kopya = uzunluk < cikti_boyu - 1 ? uzunluk : cikti_boyu - 1;
        memcpy(cikti, gelen, kopya);
        cikti[kopya] = '\0';
        gelen_dolu -= (int)(uzunluk + 1);
        memmove(gelen, satir_sonu + 1, (size_t)gelen_dolu);
    }
    return 0;
}

/* Komutu gönderir ve yanıtı ekrana yazar. Bağlantı koptuysa -1 döner. */
static int istek_gonder(SOCKET s, const char *komut) {
    char yanit[BUFFER_SIZE];

    if (send_all(s, komut, (int)strlen(komut)) != 0 || send_all(s, "\n", 1) != 0) {
        printf("Gönderme hatası. Hata Kodu: %d\n", WSAGetLastError());
        return -1;
    }
    if (satir_al(s, yanit, sizeof(yanit)) != 0) {
        printf("Sunucu bağlantısı kesildi.\n");
        return -1;
    }
    printf("Sunucudan gelen yanıt: %s\n", yanit);
    return 0;
}

/* Satış için ürün ve adet sorar, komutu doldurur. İptal edilirse 0, EOF'ta -2 döner. */
static int satis_komutu_hazirla(char *komut, size_t komut_boyu) {
    int urun, adet;

    printf("\nHangi ürün satılacak?\n");
    for (int i = 0; i < URUN_SAYISI; i++) {
        printf("%d. %s\n", i + 1, urun_adlari[i]);
    }
    printf("0. İptal\n");
    printf("Ürün: ");
    fflush(stdout);
    urun = sayi_oku();
    if (urun == -2) {
        return -2;
    }
    if (urun == 0) {
        return 0;
    }
    if (urun < 1 || urun > URUN_SAYISI) {
        printf("Geçersiz ürün!\n");
        return 0;
    }

    printf("Adet: ");
    fflush(stdout);
    adet = sayi_oku();
    if (adet == -2) {
        return -2;
    }
    if (adet <= 0) {
        printf("Geçersiz adet! Pozitif bir sayı girin.\n");
        return 0;
    }

    snprintf(komut, komut_boyu, "SAT %s %d", urun_kodlari[urun - 1], adet);
    return 1;
}

int main(int argc, char *argv[]) {
    SOCKET client_socket;
    struct sockaddr_in server;
    const char *host = argc > 1 ? argv[1] : DEFAULT_HOST;
    char komut[64];
    int secim;

    SetConsoleOutputCP(CP_UTF8);
    initialize_winsock();

    if ((client_socket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Socket oluşturulamadı. Hata Kodu: %d\n", WSAGetLastError());
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Socket oluşturuldu.\n");

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(host);
    server.sin_port = htons(PORT);
    if (server.sin_addr.s_addr == INADDR_NONE) {
        printf("Geçersiz IP adresi: %s\n", host);
        closesocket(client_socket);
        WSACleanup();
        exit(EXIT_FAILURE);
    }

    if (connect(client_socket, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        printf("Bağlantı başarısız. Hata Kodu: %d\n", WSAGetLastError());
        closesocket(client_socket);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Sunucuya bağlanıldı (%s:%d).\n", host, PORT);

    while (1) {
        menu_goster();
        secim = sayi_oku();

        if (secim == -2 || secim == 0) {
            printf("Çıkış yapılıyor...\n");
            send_all(client_socket, "EXIT\n", 5);
            break;
        }

        if (secim >= 1 && secim <= URUN_SAYISI) {
            snprintf(komut, sizeof(komut), "%s", urun_kodlari[secim - 1]);
        } else if (secim == 6) {
            snprintf(komut, sizeof(komut), "LISTE");
        } else if (secim == 7) {
            int durum = satis_komutu_hazirla(komut, sizeof(komut));
            if (durum == -2) {
                printf("Çıkış yapılıyor...\n");
                send_all(client_socket, "EXIT\n", 5);
                break;
            }
            if (durum == 0) {
                continue;
            }
        } else {
            printf("Geçersiz seçim!\n");
            continue;
        }

        if (istek_gonder(client_socket, komut) != 0) {
            break;
        }
    }

    closesocket(client_socket);
    WSACleanup();
    return 0;
}
