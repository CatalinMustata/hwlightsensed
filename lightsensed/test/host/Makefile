# Host-side unit tests (no ESP-IDF needed): `make -C test/host test`
CC ?= cc
test: test_tcs_math
	./test_tcs_math
test_tcs_math: test_tcs_math.c ../../components/tcs34725/tcs_math.c
	$(CC) -std=c11 -Wall -Wextra -I../../components/tcs34725/include -o $@ $^ -lm
clean:
	rm -f test_tcs_math
