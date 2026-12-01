ASFLAGS := -m64
CFLAGS  := -m64 -g -std=c99 -Wall -D_GNU_SOURCE -static
LDFLAGS := -m64
LDLIBS  := -lcrypto
PROGS   := zookld zookfs zookd

all: $(PROGS)
.PHONY: all

zookld zookd zookfs: %: %.o http.o

# Lab 1 shellcode: shellcode.bin is the raw machine code assembled from
# shellcode.S, and run-shellcode loads a .bin file and runs it.
%.bin: %.o
	objcopy -S -O binary -j .text $< $@

.PHONY: shellcode
shellcode: shellcode.bin run-shellcode


# Unit tests for the request parser in http.c, built with AddressSanitizer
# so that any buffer overflow fails the run. Needs no root or chroot.
.PHONY: test
test: http_test
	./http_test

http_test: tests/http_test.c http.c http.h
	$(CC) -m64 -g -std=c99 -Wall -D_GNU_SOURCE -fsanitize=address,undefined -I. -o $@ tests/http_test.c http.c

.PHONY: check
check:
	./check_lab2.py
	./check_lab2_part4.py

.PHONY: setup
setup:
	./chroot-setup.sh



.PHONY: fix-flask
fix-flask: fix-flask.sh
	./fix-flask.sh

.PHONY: clean
clean:
	rm -f *.o *.pyc *.bin $(PROGS) run-shellcode http_test


lab%-handin.tar.gz: clean
	tar cf - `find . -type f | grep -v '^\.*$$' | grep -v '/CVS/' | grep -v '/\.svn/' | grep -v '/\.git/' | grep -v 'lab[0-9].*\.tar\.gz' | grep -v '/submit.token$$' | grep -v libz3str.so` | gzip > $@

.PHONY: prepare-submit
prepare-submit: lab2-handin.tar.gz

.PHONY: prepare-submit-a
prepare-submit-a: lab2a-handin.tar.gz

.PHONY: prepare-submit-b
prepare-submit-b: lab2b-handin.tar.gz

.PHONY: submit-a
submit-a: lab2a-handin.tar.gz
	./submit.py $<

.PHONY: submit-b
submit-b: lab2b-handin.tar.gz
	./submit.py $<

.PHONY: submit
submit: lab2-handin.tar.gz
	./submit.py $<

.PRECIOUS: lab2-handin.tar.gz
