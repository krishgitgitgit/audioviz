CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -Ikissfft
LDLIBS  = -lSDL3 -lm

TARGET  = audioVisualizer
SRCS    = audioVisualizer.c kissfft/kiss_fft.c kissfft/kiss_fftr.c
OBJS    = $(SRCS:.c=.o)
DEPS    = $(OBJS:.o=.d)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

.PHONY: clean
clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)