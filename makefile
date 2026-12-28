CC       := gcc
PREPRO   := -Iinclude -MMD -MP
WARNINGS := -Wall -Wextra -pedantic
LDLIBS   := -lm
ADDRSAN      := -fsanitize=address -fno-omit-frame-pointer

MISO_VERSION ?= dev
MAINFLAGS := -O2
TESTFLAGS := -O0 -g $(ADDRSAN)
PERFFLAGS := -O2 -g 

LIBFILES := $(wildcard src/lib/*.c)

MAINOBJ := $(patsubst src/%.c,build/main/%.o,$(LIBFILES) src/app/main.c)
TESTOBJ := $(patsubst src/%.c,build/test/%.o,$(LIBFILES) src/app/test.c)
PERFOBJ := $(patsubst src/%.c,build/perf/%.o,$(LIBFILES) src/app/perf.c)

.PHONY: all clean init perf-time perf-lines
.DELETE_ON_ERROR:

all: main

main: $(MAINOBJ)
	$(CC) $^ $(LDLIBS) -o $@
test: $(TESTOBJ)
	$(CC) $(ADDRSAN) $^ $(LDLIBS) -o $@
perf-build: $(PERFOBJ)
	$(CC) $^ $(LDLIBS) -o $@
gauntlet:
	fastchess \
	   	-engine cmd=./main name=main   \
		-engine cmd=stockfish name=SF_1500 option.UCI_LimitStrength=true option.UCI_Elo=1500 \
		-engine cmd=stockfish name=SF_2000 option.UCI_LimitStrength=true option.UCI_Elo=2000 \
		-engine cmd=stockfish name=SF_2500 option.UCI_LimitStrength=true option.UCI_Elo=2500 \
		-each tc=10+0.1 -openings file=openings.epd format=epd order=random \
		-tournament gauntlet -rounds 20 -repeat   -concurrency 4   -pgnout file=res.pgn

# Recompile the UCI identity when switching versions without a clean build.
.PHONY: FORCE
build/main/app/main.o: FORCE
build/main/app/main.o: override MAINFLAGS += -DMISO_VERSION='"$(MISO_VERSION)"'

build/main/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(PREPRO) $(WARNINGS) $(MAINFLAGS) -c $< -o $@
build/test/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(PREPRO) $(WARNINGS) $(TESTFLAGS) -c $< -o $@
build/perf/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(PREPRO) $(WARNINGS) $(PERFFLAGS) -c $< -o $@

perf.data: perf-build
	perf record -F 100 -o $@ ./$<
perf-basic: perf.data
	perf report > basic-res.txt

clean:
	$(RM) -r build main test perf-build perf.data perf.data.old lines-res.txt time-res.txt

init:
	mkdir -p include src/app src/lib
	touch src/app/main.c src/app/test.c src/app/perf.c

-include $(MAINOBJ:.o=.d) $(TESTOBJ:.o=.d) $(PERFOBJ:.o=.d)
