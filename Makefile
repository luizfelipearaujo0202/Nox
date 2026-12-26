CC = gcc

CFLAGS = \
	-Wall \
	-Wextra \
	-Werror \
	-Wpedantic \
	-std=c11 \
	-fsanitize=address,undefined \
	-pthread \
	-g \
	-D_POSIX_C_SOURCE=200809L

LDLIBS = -lm -pthread

TARGET = nox
BUILD_DIR = build

SRC = \
	main.c \
\
	semantic_analyzer/semantic_analyzer.c \
\
	aux_files/mem_logger.c \
\
	bc_compiler/bc_lifetime.c \
	bc_compiler/bc_flow.c \
	bc_compiler/bc_statements.c \
\
	virtual_machine/vm_lifetime.c \
	virtual_machine/vm_pointer_control.c \
	virtual_machine/vm_value_control.c

OBJ = $(addprefix $(BUILD_DIR)/,$(SRC:.c=.o))
DEP = $(OBJ:.o=.d)

.PHONY: all clean rebuild

all: $(TARGET)
	@echo "[BUILD] Done"

$(TARGET): $(OBJ)
	@echo "[BUILD] Linking executable"
	@$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "[BUILD] Compiling $<"
	@$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEP)

clean:
	@echo "[BUILD] Cleaning project"
	@rm -rf $(BUILD_DIR) $(TARGET)
	@echo "[BUILD] Done"

rebuild: clean all