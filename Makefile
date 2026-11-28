ZOV ?= zov
OUTPUT ?= zovfmt

.PHONY: all clean

all: $(OUTPUT)

$(OUTPUT): src/main.zov
	$(ZOV) src/main.zov -o $(OUTPUT)

clean:
	rm -f $(OUTPUT)
