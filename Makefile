CC ?= cc
.PHONY: test firmware clean
test:
	mkdir -p build
	$(CC) -std=c99 -Wall -Wextra -Werror -pedantic -O2 tests/test_repeater.c -o build/test_repeater
	./build/test_repeater
firmware:
	bash scripts/build-firmware.sh
clean:
	rm -rf build
