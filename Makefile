YACC = bison
LEX = flex
CC = gcc
CFLAGS = -O2 -Wall -Wextra -std=gnu99

saxx: saxx.c decl.tab.c decl.yy.c saxx.h
	$(CC) $(CFLAGS) -o $@ saxx.c decl.tab.c decl.yy.c
decl.tab.c decl.tab.h: decl.y saxx.h
	$(YACC) -d -o decl.tab.c decl.y
decl.yy.c: decl.l decl.tab.h
	$(LEX) -o $@ decl.l
check: saxx
	tests/run_examples.sh $(AXX)
	tests/randcond.py $(AXX) x86 1 200
	tests/randcond.py $(AXX) rv 1 200
	tests/randcond.py $(AXX) rvfar 1 200
	tests/randcond.py $(AXX) a64 1 200
	tests/errors.sh
	tests/saved.sh
	tests/randproc.py $(AXX) x86 1 200
	tests/randproc.py $(AXX) rv 1 200
	tests/randproc.py $(AXX) rvfar 1 200
	tests/randproc.py $(AXX) a64 1 200
	tests/abi.py $(AXX) x86
	tests/abi.py $(AXX) rv
	tests/abi.py $(AXX) rvfar
	tests/abi.py $(AXX) a64
	tests/randtype.py $(AXX) x86 1 200
	tests/randtype.py $(AXX) rv 1 200
	tests/randtype.py $(AXX) rvfar 1 200
	tests/randtype.py $(AXX) a64 1 200
	hla/tests/run.sh $(AXX)
	hla/tests/errors.sh
	AXX=$(AXX) hla/tests/randhla.py 1 200
clean:
	rm -f saxx decl.tab.c decl.tab.h decl.yy.c
.PHONY: clean check
