SRC_DIR = src/
BUILD_DIR = build/

CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = -lssl -lcrypto
TARGET = tls_chat

# Define the names of the certificate files
CREDS_DIR = creds/
CERT_KEY = key.pem
CERT_FILE = cert.pem

all: $(TARGET)

$(TARGET): $(SRC_DIR)tls_chat.c $(CREDS_DIR)$(CERT_KEY) $(CREDS_DIR)$(CERT_FILE)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $(BUILD_DIR)$(TARGET) $(SRC_DIR)tls_chat.c $(LDFLAGS)

# A rule to generate the certificates
# It will only run if key.pem or cert.pem do not exist
$(CREDS_DIR)$(CERT_KEY) $(CREDS_DIR)$(CERT_FILE):
	@echo "Certs not found, generating new ones..."
	@mkdir -p $(CREDS_DIR)
	@openssl req -x509 -nodes -days 365 -newkey ec:<(openssl ecparam -name prime256v1) -keyout $(CREDS_DIR)$(CERT_KEY) -out $(CREDS_DIR)$(CERT_FILE) -subj "/CN=localhost"
	@echo "Certs generated successfully."

clean:
	rm -rf $(BUILD_DIR) $(CREDS_DIR)
