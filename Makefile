CC       = gcc
MPICC    = mpicc
CFLAGS   = -Wall -Wextra -O2 -std=c99
LDFLAGS  = -lm

SRC_DIR      = src
COMMON_DIR   = $(SRC_DIR)/common
SEQ_DIR      = $(SRC_DIR)/sequential
MPI_DIR      = $(SRC_DIR)/mpi_parallel
TEST_DIR     = tests
DATA_DIR     = data

COMMON_SRC   = $(wildcard $(COMMON_DIR)/*.c)
COMMON_OBJ   = $(COMMON_SRC:.c=.o)
SEQ_SRC      = $(wildcard $(SEQ_DIR)/*.c)
SEQ_OBJ      = $(SEQ_SRC:.c=.o)
MPI_SRC      = $(wildcard $(MPI_DIR)/*.c)
MPI_OBJ      = $(MPI_SRC:.c=.o)

SEQ_BIN      = word_count_seq
MPI_BIN      = word_count_mpi
TEST_BIN     = $(TEST_DIR)/test_common

.PHONY: all seq mpi clean test_seq test_mpi test

all: seq mpi

seq: $(SEQ_BIN)
$(SEQ_BIN): $(SEQ_OBJ) $(COMMON_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

mpi: $(MPI_BIN)
$(MPI_BIN): $(MPI_OBJ) $(COMMON_OBJ)
	$(MPICC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_DIR)/test_common.c $(COMMON_OBJ)
	$(CC) $(CFLAGS) -I$(COMMON_DIR) -o $@ $^ $(LDFLAGS)

$(COMMON_DIR)/%.o: $(COMMON_DIR)/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(SEQ_DIR)/%.o: $(SEQ_DIR)/%.c
	$(CC) $(CFLAGS) -I$(COMMON_DIR) -c -o $@ $<

$(MPI_DIR)/%.o: $(MPI_DIR)/%.c
	$(MPICC) $(CFLAGS) -I$(COMMON_DIR) -c -o $@ $<

test_seq: $(SEQ_BIN)
	./$(SEQ_BIN) $(DATA_DIR)/sample.txt results/sample_seq.csv 10

test_mpi: $(MPI_BIN)
	mpirun -np 4 ./$(MPI_BIN) $(DATA_DIR)/sample.txt results/sample_mpi.csv 10

clean:
	rm -f $(COMMON_DIR)/*.o $(SEQ_DIR)/*.o $(MPI_DIR)/*.o $(SEQ_BIN) $(MPI_BIN) $(TEST_BIN) $(TEST_BIN).exe
