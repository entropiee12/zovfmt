ifeq ($(OS),Windows_NT)
  EXEEXT = .exe
endif

ZOV ?= zov
OUTPUT ?= zovfmt$(EXEEXT)
ZOVFLAGS ?=

.PHONY: all test clean

all: $(OUTPUT)

test: $(OUTPUT)
ifeq ($(OS),Windows_NT)
	python tests/platform_smoke.py ./$(OUTPUT)
else
	ZOVFMT="$(CURDIR)/$(OUTPUT)" sh tests/smoke.sh
endif

$(OUTPUT): src/main.zov zov.toml include/zovfmt_dirent.h
	$(ZOV) build $(ZOVFLAGS)
	cp target/zovfmt$(EXEEXT) $(OUTPUT)

clean:
	rm -f $(OUTPUT) target/zovfmt$(EXEEXT)
