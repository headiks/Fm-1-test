.PHONY: test
test:
	gcc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Itests/include -DFOMA_USB_AUDIO=1 tests/host.c -lm -o /tmp/dark-fm-test
	/tmp/dark-fm-test
