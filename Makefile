CC = mpicc
CFLAGS = -Wall -O2 -Iinclude
SRC_DIR = src
OBJ_DIR = obj
BIN = hostname_search

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run:
	mpirun -np 4 ./$(BIN)

clean:
	rm -rf $(OBJ_DIR) $(BIN)
