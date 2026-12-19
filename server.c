#include <stdio.h>
#include <winsock2.h>
#include <windows.h>
#include <string.h>
#include <stdlib.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUFFER_SIZE 1024

int stok_kek = 60, stok_pogaca = 40, stok_borek = 30, stok_meyve_suyu = 65, stok_yas_pasta = 12;

void print_menu() {
    printf("=== STOK TAKIP SISTEMI ===\n");
    printf("1. Kek stoğunu görüntüle (KEK)\n");
    printf("2. Meyve suyu stoğunu görüntüle (MEYVE_SUYU)\n");
    printf("3. Poğaça stoğunu görüntüle (POGACA)\n");
    printf("4. Börek stoğunu görüntüle (BOREK)\n");
    printf("5. Yaş pasta stoğunu görüntüle (YAS_PASTA)\n");
    printf("Çıkış yapmak için 'EXIT' yazın.\n");
    printf("==========================\n");
}

void initialize_winsock() {
    WSADATA wsa;
    printf("Winsock başlatılıyor...\n");
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Winsock başlatılamadı. Hata Kodu: %d\n", WSAGetLastError());
        exit(EXIT_FAILURE);
    }
    printf("Winsock başlatıldı.\n");
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    initialize_winsock();

    SOCKET server_socket, client_socket;
    struct sockaddr_in server, client;
    int client_len, recv_size;
    char buffer[BUFFER_SIZE];
    char response[BUFFER_SIZE + 64];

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

    if (listen(server_socket, 3) == SOCKET_ERROR) {
        printf("Listen başarısız. Hata Kodu: %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        exit(EXIT_FAILURE);
    }

    while (1) {
        printf("Bağlantılar bekleniyor...\n");

        client_len = sizeof(struct sockaddr_in);
        client_socket = accept(server_socket, (struct sockaddr *)&client, &client_len);
        if (client_socket == INVALID_SOCKET) {
            printf("Bağlantı kabul edilemedi. Hata Kodu: %d\n", WSAGetLastError());
            continue;
        }
        printf("Bağlantı kabul edildi.\n");

        print_menu();

        
        while ((recv_size = recv(client_socket, buffer, BUFFER_SIZE - 1, 0)) > 0) {
            buffer[recv_size] = '\0'; 
            printf("İstemciden gelen mesaj: %s\n", buffer);

            
            if (strcmp(buffer, "KEK") == 0) {
                snprintf(response, sizeof(response), "Kek stoğu: %d", stok_kek);
            } else if (strcmp(buffer, "MEYVE_SUYU") == 0) {
                snprintf(response, sizeof(response), "Meyve suyu stoğu: %d", stok_meyve_suyu);
            } else if (strcmp(buffer, "POGACA") == 0) {
                snprintf(response, sizeof(response), "Poğaça stoğu: %d", stok_pogaca);
            } else if (strcmp(buffer, "BOREK") == 0) {
                snprintf(response, sizeof(response), "Börek stoğu: %d", stok_borek);
            } else if (strcmp(buffer, "YAS_PASTA") == 0) {
                snprintf(response, sizeof(response), "Yaş pasta stoğu: %d", stok_yas_pasta);
            } else if (strcmp(buffer, "EXIT") == 0) {
                printf("İstemci bağlantıyı sonlandırdı.\n");
                break;
            } else {
                snprintf(response, sizeof(response), "Bilinmeyen istek: %s", buffer);
            }

        
            send(client_socket, response, (int)strlen(response), 0);
        }

        if (recv_size == 0) {
            printf("İstemci bağlantıyı kapattı.\n");
        } else if (recv_size == SOCKET_ERROR) {
            printf("recv hatası. Hata Kodu: %d\n", WSAGetLastError());
        }

        closesocket(client_socket);
    }

    closesocket(server_socket);
    WSACleanup();

    return 0;
}
