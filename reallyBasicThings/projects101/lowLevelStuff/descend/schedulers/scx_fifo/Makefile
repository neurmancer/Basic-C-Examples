# Point SCX_DIR at a checkout of https://github.com/sched-ext/scx-c-examples
SCX_DIR ?= ../scx-c-examples
ARCH := $(shell uname -m)
ifeq ($(ARCH),x86_64)
TARGET_ARCH := x86
else ifeq ($(ARCH),aarch64)
TARGET_ARCH := arm64
else
TARGET_ARCH := $(ARCH)
endif
BPF_CLANG ?= clang
BPFTOOL ?= $(if $(wildcard .tools/bpftool),.tools/bpftool,bpftool)
BUILD := build
INCLUDES := -I$(SCX_DIR)/scheds/include -I$(SCX_DIR)/scheds/include/bpf-compat \
            -I$(SCX_DIR)/scheds/include/lib -I$(SCX_DIR)/scheds/vmlinux \
            -I$(SCX_DIR)/scheds/vmlinux/arch/$(TARGET_ARCH)

.PHONY: all clean compile-commands
all: compile-commands $(BUILD)/fifo

compile-commands: $(BUILD)/configure_editor
	$(BUILD)/configure_editor "$(SCX_DIR)" "$(TARGET_ARCH)" "$(BPF_CLANG)"

$(BUILD)/configure_editor: configure_editor.c | $(BUILD)
	$(CC) -std=c11 -Wall -Wextra $< -o $@

$(BUILD):
	mkdir -p $@

$(BUILD)/fifo.bpf.o: fifo.bpf.c | $(BUILD)
	$(BPF_CLANG) -g -O2 -target bpf -mcpu=v3 -D__TARGET_ARCH_$(TARGET_ARCH) $(INCLUDES) $$(pkg-config --cflags libbpf) -c $< -o $@

$(BUILD)/fifo.bpf.skel.h: $(BUILD)/fifo.bpf.o
	$(BPFTOOL) gen skeleton $< name fifo > $@.tmp
	mv $@.tmp $@

$(BUILD)/fifo: fifo.c $(BUILD)/fifo.bpf.skel.h
	$(CC) -std=gnu11 -Wall -Wextra $(INCLUDES) -I$(BUILD) $$(pkg-config --cflags libbpf) $< -o $@ $$(pkg-config --libs libbpf) -lelf -lz -lzstd -lpthread

clean:
	rm -rf $(BUILD)
