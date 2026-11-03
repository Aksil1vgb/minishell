# --- Variables ---
CC      = gcc
CFLAGS  = -std=c2x -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -pedantic -g -Iinclude -MMD -MP
TARGET  = minishell
SRCDIR  = src
OBJDIR  = obj
SRCS    = $(wildcard $(SRCDIR)/*.c)
OBJS    = $(SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
DEPS    = $(OBJS:.o=.d)

# --- Regle par defaut ---
all: $(TARGET)

# --- Edition de liens ---
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

# --- Compilation des .c en .o ---
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

# --- Dependances automatiques (.h) ---
-include $(DEPS)

# --- Tests ---
test: $(TARGET)
	bash tests/run.sh

valgrind: $(TARGET)
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) < tests/cas/simple.txt

# --- Nettoyage ---
clean:
	rm -rf $(OBJDIR) $(TARGET)

re: clean all

.PHONY: all clean re test valgrind