#include <stdio.h>
#include <winsock2.h>
#include <windows.h>
#include <string.h>
#include <stdlib.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 1024

void initialize_winsock() {
    WSADATA wsa;
    printf("Winsock başlatılıyor...\n");
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Winsock başlatılamadı. Hata Kodu: %d\n", WSAGetLastError());
        exit(EXIT_FAILURE);
    }
    printf("Winsock başlatıldı.\n");
}

void menu_goster() {
    printf("\nMENÜ:\n");
    printf("1. Kek stok\n");
    printf("2. Meyve suyu stok\n");
    printf("3. Poğaça stok\n");
    printf("4. Börek stok\n");
    printf("5. Yaş pasta stok\n");
    printf("6. Çıkış\n");
    printf("Seçiminizi yapın: ");
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    initialize_winsock();

    SOCKET client_socket;
    struct sockaddr_in server;
    char buffer[BUFFER_SIZE];
    int secim, recv_size, c;

    if ((client_socket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Socket oluşturulamadı. Hata Kodu: %d\n", WSAGetLastError());
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Socket oluşturuldu.\n");

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_port = htons(PORT);

    if (connect(client_socket, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        printf("Bağlantı başarısız. Hata Kodu: %d\n", WSAGetLastError());
        closesocket(client_socket);
        WSACleanup();
        exit(EXIT_FAILURE);
    }
    printf("Sunucuya bağlanıldı.\n");

    while (1) {
        menu_goster();
        if (scanf("%d", &secim) != 1) {
            secim = -1;
        }
        while ((c = getchar()) != '\n' && c != EOF) { }
        if (c == EOF) {
            secim = 6;
        }

        switch (secim) {
            case 1: strcpy(buffer, "KEK"); break;
            case 2: strcpy(buffer, "MEYVE_SUYU"); break;
            case 3: strcpy(buffer, "POGACA"); break;
            case 4: strcpy(buffer, "BOREK"); break;
            case 5: strcpy(buffer, "YAS_PASTA"); break;
            case 6:
                printf("Çıkış yapılıyor...\n");
                send(client_socket, "EXIT", 4, 0);
                closesocket(client_socket);
                WSACleanup();
                return 0;
            default: printf("Geçersiz seçim!\n"); continue;
        }

        if (send(client_socket, buffer, (int)strlen(buffer), 0) == SOCKET_ERROR) {
            printf("Gönderme hatası. Hata Kodu: %d\n", WSAGetLastError());
            break;
        }

        recv_size = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
        if (recv_size > 0) {
            buffer[recv_size] = '\0';
            printf("Sunucudan gelen yanıt: %s\n", buffer);
        } else {
            printf("Sunucu bağlantısı kesildi.\n");
            break;
        }
    }

    closesocket(client_socket);
    WSACleanup();
    return 0;
}
