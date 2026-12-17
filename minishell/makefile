CC := gcc
CFLAGS := -Wall -Wextra -g
SRCS := $(wildcard *.c)
OBJS := $(patsubst %.c,%.o,$(SRCS))

minishell: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) minishell