#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// Networking headers
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/select.h>

// OpenSSL headers
#include <openssl/ssl.h>
#include <openssl/err.h>

#define BUFFER_SIZE 1024

// Create an SSL context
SSL_CTX *create_context(int is_listening) {
    const SSL_METHOD *method;
    SSL_CTX *ctx;

    if (is_listening) {
        method = TLS_server_method(); // For listening mode
    } else {
        method = TLS_client_method(); // For connection mode
    }

    ctx = SSL_CTX_new(method);
    if (!ctx) {
        perror("[*] Unable to create SSL context");
        ERR_print_errors_fp(stderr);
        exit(EXIT_FAILURE);
    }

    if (is_listening) {
        // Load the server certificate
        if (SSL_CTX_use_certificate_file(ctx, "../creds/cert.pem", SSL_FILETYPE_PEM) <= 0) {
            ERR_print_errors_fp(stderr);
            exit(EXIT_FAILURE);
        }
        // Load the server private key
        if (SSL_CTX_use_PrivateKey_file(ctx, "../creds/key.pem", SSL_FILETYPE_PEM) <= 0) {
            ERR_print_errors_fp(stderr);
            exit(EXIT_FAILURE);
        }
    }

    return ctx;
}

void chat_loop(SSL *ssl) {
    char buffer[BUFFER_SIZE];
    fd_set read_fds;

    printf("[+] Secure connection established. Start chatting! \n");

    while (1) {
        printf("You: ");
        fflush(stdout);

        FD_ZERO(&read_fds);
        FD_SET(STDIN_FILENO, &read_fds); // Monitor keyboard input
        FD_SET(SSL_get_fd(ssl), &read_fds); // Monitor socket for incoming messages

        // Wait for activity on either stdin or the socket
        int activity = select(SSL_get_fd(ssl) + 1, &read_fds, NULL, NULL, NULL);

        if ((activity < 0) && (errno != EINTR)) {
            perror("[*] select error");
            break;
        }

        // Check for an incoming message from the peer
        if (FD_ISSET(SSL_get_fd(ssl), &read_fds)) {
            int bytes = SSL_read(ssl, buffer, sizeof(buffer) - 1);
            if (bytes > 0) {
                buffer[bytes] = 0;
                // \r       : Carriage Return (moves cursor to the start of the line).
                // \x1b[2K  : ANSI escape code to clear the entire line.
                printf("\r\x1b[2KPeer: %s", buffer);
                // The received buffer from fgets on the other side will contain a newline,
                // so the cursor naturally moves to the next line for the new prompt.
            } else {
                 // Peer closed connection or error
                 printf("\r\x1b[2K[-] Peer disconnected.\n");
                 break;
            }
        }

        // Check for user input from the keyboard
        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
                if (SSL_write(ssl, buffer, strlen(buffer)) <= 0) {
                    ERR_print_errors_fp(stderr);
                    break;
                }
            } else {
                // Ctrl+D (EOF)
                printf("\n[-] You have disconnected.\n");
                break;
            }
        }
    }
}


// listening mode logic
void listen_on(int port) {
    int sock;
    struct sockaddr_in addr;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("[*] Unable to create socket");
        exit(EXIT_FAILURE);
    }

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("[*] Unable to bind");
        exit(EXIT_FAILURE);
    }

    if (listen(sock, 1) < 0) {
        perror("[*] Unable to listen");
        exit(EXIT_FAILURE);
    }

    printf("[+] Listening on port %d...\n", port);

    SSL_CTX *ctx = create_context(1); // 1 for listening mode

    while(1) {
        struct sockaddr_in client_addr;
        uint len = sizeof(client_addr);
        int client = accept(sock, (struct sockaddr*)&client_addr, &len);
        if (client < 0) {
            perror("[*] Unable to accept");
            continue;
        }

        printf("[+] Connection accepted from %s:%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        SSL *ssl = SSL_new(ctx);
        SSL_set_fd(ssl, client);

        SSL_set_verify(ssl, SSL_VERIFY_NONE, NULL);

        if (SSL_accept(ssl) <= 0) {
            ERR_print_errors_fp(stderr);
        } else {
            const char *greeting_message = "Hello from the another peer!\n";
            SSL_write(ssl, greeting_message, strlen(greeting_message));
            chat_loop(ssl);
        }

        SSL_shutdown(ssl);
        SSL_free(ssl);
        close(client);
        break;
    }

    close(sock);
    SSL_CTX_free(ctx);
}

// Connect mode logic
void connect_to(const char *host, int port) {
    int sock;
    struct sockaddr_in addr;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("[*] Unable to create socket");
        exit(EXIT_FAILURE);
    }

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
        perror("[-] Invalid address or Address not supported");
        exit(EXIT_FAILURE);
    }

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("[*] Unable to connect");
        exit(EXIT_FAILURE);
    }

    printf("[+] Connected to peer %s:%d\n", host, port);

    SSL_CTX *ctx = create_context(0); // 0 for connection mode
    SSL *ssl = SSL_new(ctx);
    SSL_set_fd(ssl, sock);

    if (SSL_connect(ssl) <= 0) {
        ERR_print_errors_fp(stderr);
    } else {
        chat_loop(ssl);
    }

    SSL_shutdown(ssl);
    SSL_free(ssl);
    close(sock);
    SSL_CTX_free(ctx);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage:\n");
        fprintf(stderr, "  %s -l <port> (to listen/run as server)\n", argv[0]);
        fprintf(stderr, "  %s -c <host>:<port> (to connect/run as client)\n", argv[0]);
        fprintf(stderr, "  Ctrl+D to exit chat session\n");
        return 1;
    }

    // inializing Openssl's stuff
    SSL_load_error_strings();
    OpenSSL_add_ssl_algorithms();

    if (strcmp(argv[1], "-l") == 0) {
        int port = atoi(argv[2]);
        listen_on(port);
    } else if (strcmp(argv[1], "-c") == 0) {
        char *host = strtok(argv[2], ":");
        char *port_str = strtok(NULL, ":");
        if (!host || !port_str) {
            fprintf(stderr, "[-] Invalid host:port format\n");
            return 1;
        }
        int port = atoi(port_str);
        connect_to(host, port);
    } else {
        fprintf(stderr, "[-] Invalid arguments.\n");
        return 1;
    }

    // cleaning up Openssl stuff created
    EVP_cleanup();

    return 0;
}
