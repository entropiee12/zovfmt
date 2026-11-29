ZOV ?= zov
OUTPUT ?= zovfmt

.PHONY: all test clean

all: $(OUTPUT)

test: $(OUTPUT)
	./tests/smoke.sh

$(OUTPUT): src/main.zov zov.toml include/zovfmt_dirent.h
	$(ZOV) build
	cp target/zovfmt $(OUTPUT)

clean:
	rm -f $(OUTPUT) target/zovfmt
