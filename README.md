# TLS Chat

A minimal, end-to-end encrypted text chat program written in C. This project utilizes Linux TCP sockets for networking, the `select()` system call for I/O multiplexing, and OpenSSL for establishing a secure TLS connection between a client and a server.

## Implementation Overview

* **Networking:** Utilizes standard Linux TCP sockets (`SOCK_STREAM`) for reliable, ordered data transmission.
* **Concurrency:** Employs the `select()` system call to monitor both standard input (`STDIN`) and the network socket simultaneously. *Reason:* This allows the program to handle incoming network messages and user typing concurrently within a single thread, completely avoiding blocking operations without the complexity of multi-threading.
* **Security:** Cryptographic operations are handled by OpenSSL (`libssl` and `libcrypto`). The raw TCP socket is wrapped in a TLS structure to ensure all transmitted text is encrypted in transit.
* **Automated Credential Generation:** The build process automatically generates a self-signed Elliptic Curve (ECDSA `prime256v1`) certificate and private key. *Reason:* ECDSA provides robust security with a significantly smaller key size and lower computational overhead compared to traditional RSA keys.

## Dependencies

To compile and run this project, ensure the following are installed on your Linux system:

* **gcc**: The GNU C Compiler.
* **make**: To execute the build rules.
* **openssl**: The OpenSSL command-line tool (used by the Makefile to generate certificates).
* **libssl-dev** (Ubuntu/Debian) or **openssl-devel** (RHEL/CentOS): The OpenSSL development headers and libraries.

## Compilation

To build the project, navigate to the project root directory and run:


```

```text
README.md created successfully.

```bash
make

```

**Build Process Details:**
The `all` rule in the Makefile checks for the existence of `creds/key.pem` and `creds/cert.pem`. If they are not found, it automatically invokes the OpenSSL CLI to generate a new self-signed certificate valid for 365 days. After verifying or generating the cryptographic materials, it compiles `src/tls_chat.c` into the `build/` directory, dynamically linking against the required libraries (`-lssl` and `-lcrypto`).

To clean the generated binaries and credential files, run:

```bash
make clean

```

## Usage

The compiled executable is placed in the `build/` directory. You can run the application as either the listening server or the connecting client.

### 1. Run as Server

To start the chat application in listening mode:

```bash
./build/tls_chat -l <port>

```

*Example: `./build/tls_chat -l 8080*`

### 2. Run as Client

To connect to a running server instance:

```bash
./build/tls_chat -c <host>:<port>

```

*Example: `./build/tls_chat -c 127.0.0.1:8080*`

### Exiting the Chat

During an active session, press **`Ctrl+D`** (End-of-File) in the terminal to cleanly terminate the chat session, shut down the TLS connection, and close the sockets.
