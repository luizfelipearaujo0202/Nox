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
	parser/parser_expr.c   \
	parser/parser_assign.c \
	parser/parser_block.c  \
	parser/parser_cond.c   \
	parser/parser_flow.c   \
\
	semantic_analyzer/sema_visit.c   \
	semantic_analyzer/sema_expr.c    \
	semantic_analyzer/sema_assign.c  \
	semantic_analyzer/sema_block.c   \
	semantic_analyzer/sema_context.c \
	semantic_analyzer/sema_cond.c    \
	semantic_analyzer/sema_loop.c    \
\
	aux_files/mem_logger.c \
\
	bc_compiler/bc_lifetime.c   \
	bc_compiler/bc_flow.c       \
	bc_compiler/bc_cond.c \
	bc_compiler/bc_assign.c \
\
	virtual_machine/vm_lifetime.c        \
	virtual_machine/vm_pointer_control.c \
	virtual_machine/vm_value_control.c   \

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