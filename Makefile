CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude -pthread
BUILD_DIR = build
SRC_DIR = src

COMMON_SRCS = $(SRC_DIR)/common/net_utils.c \
              $(SRC_DIR)/common/time_utils.c \
              $(SRC_DIR)/common/shredder.c

SERVER_SRCS = $(SRC_DIR)/server/server_main.c \
              $(SRC_DIR)/server/handler.c \
              $(SRC_DIR)/server/reaper.c \
              $(SRC_DIR)/server/registry.c \
              $(SRC_DIR)/server/storage.c \
              $(COMMON_SRCS)

CLIENT_SRCS = $(SRC_DIR)/client/client_main.c \
              $(SRC_DIR)/client/cmd_upload.c \
              $(SRC_DIR)/client/cmd_download.c \
              $(SRC_DIR)/client/cmd_list.c \
              $(SRC_DIR)/client/cmd_expire.c \
              $(SRC_DIR)/client/cmd_burn.c \
              $(SRC_DIR)/client/cmd_local_burn.c \
              $(COMMON_SRCS)

SERVER_BIN = $(BUILD_DIR)/houdinid
CLIENT_BIN = $(BUILD_DIR)/houdini
LEGACY_SERVER = $(BUILD_DIR)/server
LEGACY_CLIENT = $(BUILD_DIR)/client

all: $(BUILD_DIR) $(SERVER_BIN) $(CLIENT_BIN) $(LEGACY_SERVER) $(LEGACY_CLIENT)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(SERVER_BIN): $(SERVER_SRCS)
	$(CC) $(CFLAGS) -o $@ $^

$(CLIENT_BIN): $(CLIENT_SRCS)
	$(CC) $(CFLAGS) -o $@ $^

$(LEGACY_SERVER): $(SERVER_BIN)
	ln -sf houdinid $@

$(LEGACY_CLIENT): $(CLIENT_BIN)
	ln -sf houdini $@

test: all
	bash tests/test_e2e.sh

memcheck: all
	@echo "[*] Running Valgrind leak detection on test suite..."
	USE_VALGRIND=1 bash tests/test_e2e.sh

clean:
	rm -rf $(BUILD_DIR) expiry.db temp.db

.PHONY: all clean test memcheck