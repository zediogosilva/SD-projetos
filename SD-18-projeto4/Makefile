# Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014

# Compilador e flags
CC = gcc
CFLAGS = -Wall -g -O2 -I$(INC_DIR) -I/usr/include -DTHREADED -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
LDFLAGS = -L/usr/lib/x86_64-linux-gnu -lprotobuf-c -lzookeeper_mt -lpthread

# Diretórios
SRC_DIR = source
OBJ_DIR = object
BIN_DIR = binary
LIB_DIR = lib
INC_DIR = include

# Protocolo
PROTOC = /usr/bin/protoc-c
PROTO_FILE = sdmessage.proto
PB_C = $(PROTO_FILE:.proto=.pb-c.c)
PB_H = $(PROTO_FILE:.proto=.pb-c.h)
PB_OBJ = $(OBJ_DIR)/$(PB_C:.c=.o)

# Ficheiros de origem
SRC_CLIENT= $(SRC_DIR)/list_client.c \
			$(SRC_DIR)/zk_clientview-private.c

SRC_SERVER= $(SRC_DIR)/list_server.c \
			$(SRC_DIR)/network_server.c \
			$(SRC_DIR)/list_skel.c \
			$(SRC_DIR)/aux-private.c \
            $(SRC_DIR)/zk_chain-private.c

SRC_COMMON= $(SRC_DIR)/message-private.c \
			$(SRC_DIR)/network_client.c \
			$(SRC_DIR)/client_stub.c \
			$(SRC_DIR)/zk_generic-private.c

SRC_LIST =  $(SRC_DIR)/data.c \
			$(SRC_DIR)/list.c

# Ficheiros objeto
OBJ_CLIENT= $(OBJ_DIR)/list_client.o \
			$(OBJ_DIR)/client_stub.o \
			$(OBJ_DIR)/network_client.o \
			$(OBJ_DIR)/zk_clientview-private.o \
			$(OBJ_DIR)/zk_generic-private.o \
			$(PB_OBJ)

OBJ_SERVER= $(OBJ_DIR)/list_server.o \
			$(OBJ_DIR)/network_server.o \
			$(OBJ_DIR)/network_client.o \
			$(OBJ_DIR)/list_skel.o \
			$(OBJ_DIR)/aux-private.o  \
			$(OBJ_DIR)/client_stub.o \
            $(OBJ_DIR)/zk_chain-private.o \
            $(OBJ_DIR)/zk_generic-private.o \
			$(PB_OBJ) 

OBJ_COMMON= $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC_COMMON))
OBJ_LIST = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC_LIST))

# Biblioteca estática
LIB_LIST = $(LIB_DIR)/liblist.a

# Targets principais
MY_CLIENT_BIN := $(BIN_DIR)/my_list_client
MY_SERVER_BIN := $(BIN_DIR)/my_list_server

all: liblist my_list_client my_list_server

my_list_client: $(MY_CLIENT_BIN)
my_list_server: $(MY_SERVER_BIN)

liblist: $(LIB_LIST)

list_client: $(BIN_DIR)/my_list_client

list_server: $(BIN_DIR)/my_list_server

# Biblioteca
$(LIB_LIST): $(OBJ_LIST) | $(LIB_DIR)
	@ar -rcs $@ $^

# Compilar ficheiros .c em .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@$(CC) $(CFLAGS) -c $< -o $@

# Compilar ficheiro protobuf
$(SRC_DIR)/$(PB_C) $(INC_DIR)/$(PB_H): $(PROTO_FILE)
	@$(PROTOC) --c_out=. $<
	@mv $(PB_H) $(INC_DIR)/
	@mv $(PB_C) $(SRC_DIR)/

# Criar executáveis
$(PB_OBJ): $(SRC_DIR)/$(PB_C) | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $(SRC_DIR)/$(PB_C) -o $@

$(MY_CLIENT_BIN): $(OBJ_CLIENT) $(OBJ_COMMON) $(LIB_LIST) | $(BIN_DIR)
	$(CC) $^ $(LDFLAGS) -L$(LIB_DIR) -llist -o $@

$(MY_SERVER_BIN): $(OBJ_SERVER) $(OBJ_COMMON) $(LIB_LIST) | $(BIN_DIR)
	$(CC) $^ $(LDFLAGS) -L$(LIB_DIR) -llist -o $@

# Limpeza
clean:
	rm -f $(OBJ_DIR)/*.o $(SRC_DIR)/$(PB_C)
	rm -f $(BIN_DIR)/my_list_client $(BIN_DIR)/my_list_server
	rm -f $(LIB_LIST)

.PHONY: all clean liblist my_list_client my_list_server
