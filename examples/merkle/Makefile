PROGRAM   := merkle
SRC_DIR   := src
BUILD_DIR := build
INCLUDE   := ../../include

SOLANA_VER := $(shell ls -d $(HOME)/.cache/solana/v*/platform-tools 2>/dev/null | sort -t/ -k7 -V | tail -1 | xargs dirname)
CLANG      ?= $(SOLANA_VER)/platform-tools/llvm/bin/clang
LLD        ?= $(SOLANA_VER)/platform-tools/llvm/bin/ld.lld

CXXFLAGS := --target=sbf -fPIC -Oz -fno-builtin -fdata-sections -I$(INCLUDE) \
            -std=c++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics
LDFLAGS  := -z notext -shared --Bdynamic -Bsymbolic --gc-sections \
            $(INCLUDE)/bpf.ld --entry entrypoint

SRCS := $(shell find $(SRC_DIR) -name '*.cpp')
OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))
SO   := $(BUILD_DIR)/program.so

.PHONY: all clean

all: $(SO)

$(SO): $(OBJS)
	$(LLD) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CLANG) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)
