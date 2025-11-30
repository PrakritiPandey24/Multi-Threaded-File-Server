#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/stat.h>

#define PORT 8080
#define BUFFER_SIZE 4096
#define MAX_PATH 256

// All files go inside this folder
const char* STORAGE_DIR = "storage";

// One mutex to prevent two threads from accessing files at the same time
pthread_mutex_t file_mutex = PTHREAD_MUTEX_INITIALIZER;

// Forward declarations
void* handle_client(void* arg);
void handle_get(int client_sock, const char* filename);
void handle_put(int client_sock, const char* filename);

// Builds a safe path inside "storage/" and blocks "../" attempts
int build_safe_path(const char* filename, char* full_path) {
    if (strstr(filename, "..") != NULL) return -1;
    snprintf(full_path, MAX_PATH, "%s/%s", STORAGE_DIR, filename);
    return 0;
}

int main() {
    // Make storage folder if missing
    mkdir(STORAGE_DIR, 0755);

    // Create server socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    // Allow quick restart of server on same port
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // Server address setup
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_fd, 10);

    printf("Server running on port %d\n", PORT);

    // Accept clients forever
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int client_sock = accept(server_fd, (struct sockaddr*)&client_addr, &len);
        if (client_sock < 0) continue;

        // Give each client its own thread
        int* p = malloc(sizeof(int));
        *p = client_sock;

        pthread_t t;
        pthread_create(&t, NULL, handle_client, p);
        pthread_detach(t);
    }

    close(server_fd);
    return 0;
}

// Each client is handled here
void* handle_client(void* arg) {
    int client_sock = *(int*)arg;
    free(arg);

    char buffer[BUFFER_SIZE];
    char method[16], filename[MAX_PATH];

    // Read request (GET or PUT)
    ssize_t n = read(client_sock, buffer, sizeof(buffer)-1);
    if (n <= 0) {
        close(client_sock);
        return NULL;
    }

    buffer[n] = '\0';

    // Extract method and filename
    if (sscanf(buffer, "%15s %255s", method, filename) != 2) {
        write(client_sock, "ERROR\n", 6);
        close(client_sock);
        return NULL;
    }

    if (strcmp(method, "GET") == 0) {
        handle_get(client_sock, filename);
    } else if (strcmp(method, "PUT") == 0) {
        handle_put(client_sock, filename);
    } else {
        write(client_sock, "ERROR\n", 6);
    }

    close(client_sock);
    return NULL;
}

// Send a file to the client
void handle_get(int client_sock, const char* filename) {
    char full_path[MAX_PATH];
    if (build_safe_path(filename, full_path) != 0) {
        write(client_sock, "ERROR\n", 6);
        return;
    }

    pthread_mutex_lock(&file_mutex);

    int fd = open(full_path, O_RDONLY);
    if (fd == -1) {
        pthread_mutex_unlock(&file_mutex);
        write(client_sock, "ERROR\n", 6);
        return;
    }

    char buf[BUFFER_SIZE];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        write(client_sock, buf, n);
    }

    close(fd);
    pthread_mutex_unlock(&file_mutex);
}

// Receive a file from the client and save it
void handle_put(int client_sock, const char* filename) {
    char full_path[MAX_PATH];
    if (build_safe_path(filename, full_path) != 0) {
        write(client_sock, "ERROR\n", 6);
        return;
    }

    pthread_mutex_lock(&file_mutex);

    int fd = open(full_path, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (fd == -1) {
        pthread_mutex_unlock(&file_mutex);
        write(client_sock, "ERROR\n", 6);
        return;
    }

    // Tell client we’re ready to receive file data
    write(client_sock, "OK\n", 3);

    char buf[BUFFER_SIZE];
    ssize_t n;
    while ((n = read(client_sock, buf, sizeof(buf))) > 0) {
        write(fd, buf, n);
    }

    close(fd);
    pthread_mutex_unlock(&file_mutex);
}
