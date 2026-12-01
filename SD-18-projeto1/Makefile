# Grupo 18
# Elementos:
# Guilherme Sarreira - 61860
# Rafael Figueiredo - 61813
# José Silva - 66014

CC = gcc
CFLAGS = -Wall -Wextra -g -I./include

SRC_DIR = source
OBJ_DIR = object
BIN_DIR = binary
TEST_DIR = tests

# Ficheiros principais do projeto
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

# Executável principal
# TARGET = $(BIN_DIR)/SD_project

# Testes fornecidos
TEST_SRCS = $(wildcard $(TEST_DIR)/*.c)
TEST_BINS = $(patsubst $(TEST_DIR)/%.c,$(BIN_DIR)/%,$(TEST_SRCS))

.PHONY: all tests clean

# Compila tudo
all: $(TARGET) $(TEST_BINS)

# Binário principal (ainda não usado, mas fica pronto)
$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@

# Binários de teste
$(BIN_DIR)/%: $(TEST_DIR)/%.c $(OBJS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@

# Objetos
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Diretórios
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Corre todos os testes
tests: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		echo "=== Running $$t ==="; \
		$$t || true; \
	done

# Limpeza
clean:
	rm -rf $(OBJ_DIR)/*.o $(BIN_DIR)/*
