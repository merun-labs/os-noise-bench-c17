CC ?= cc
CFLAGS ?= -O2 -std=c17 -Wall -Wextra -Werror -pthread
LDFLAGS ?= -lm -pthread

all: os_noise_bench

os_noise_bench: os_noise_bench.c
	$(CC) $(CFLAGS) os_noise_bench.c -o os_noise_bench $(LDFLAGS)

test: os_noise_bench
	./os_noise_bench

clean:
	rm -f os_noise_bench os_noise_bench.exe os_noise_bench.obj

.PHONY: all test clean
