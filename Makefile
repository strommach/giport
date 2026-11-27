CC      ?= cc
CXX     ?= c++
AR      ?= ar
PYTHON  ?= python3

CFLAGS_COMMON := -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude -Isrc
CFLAGS        ?= -O2 -g
SAN_FLAGS     := -fsanitize=address,undefined -fno-omit-frame-pointer

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    SHARED_EXT   := dylib
    SHARED_FLAGS := -dynamiclib
else
    SHARED_EXT   := so
    SHARED_FLAGS := -shared
endif

BUILD_DIR := build
DIST_HDR  := dist/gitport.h

LIB_SRCS := \
	src/error.c \
	src/buf.c \
	src/platform.c \
	src/sha1.c \
	src/zlib.c \
	src/pack.c \
	src/odb.c \
	src/object.c \
	src/config.c \
	src/repo.c \
	src/ref.c \
	src/ignore.c \
	src/index.c \
	src/status.c \
	src/diff.c \
	src/ops.c \
	src/merge.c

LIB_OBJS     := $(patsubst src/%.c,$(BUILD_DIR)/obj/%.o,$(LIB_SRCS))
SAN_LIB_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/obj_san/%.o,$(LIB_SRCS))
STATIC_LIB   := $(BUILD_DIR)/libgitport.a
SAN_LIB      := $(BUILD_DIR)/libgitport_san.a
SHARED_LIB   := $(BUILD_DIR)/libgitport.$(SHARED_EXT)

TEST_SRCS := \
	tests/test_core.c \
	tests/test_buf.c \
	tests/test_platform.c \
	tests/test_sha1.c \
	tests/test_zlib.c \
	tests/test_odb.c \
	tests/test_object.c \
	tests/test_config.c \
	tests/test_repo.c \
	tests/test_ref.c \
	tests/test_pack.c \
	tests/test_ignore.c \
	tests/test_index.c \
	tests/test_status.c \
	tests/test_ops_basic.c \
	tests/test_log.c \
	tests/test_diff.c \
	tests/test_branch_checkout.c \
	tests/test_merge.c

TEST_BINS := $(patsubst tests/%.c,$(BUILD_DIR)/tests/%,$(TEST_SRCS))

.PHONY: all lib single-header test test-single-header docs clean

all: lib single-header

lib: $(STATIC_LIB) $(SHARED_LIB)

$(BUILD_DIR)/obj/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_COMMON) $(CFLAGS) -fPIC -c $< -o $@

$(BUILD_DIR)/obj_san/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_COMMON) -g $(SAN_FLAGS) -c $< -o $@

$(STATIC_LIB): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^

$(SAN_LIB): $(SAN_LIB_OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^

$(SHARED_LIB): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_COMMON) $(CFLAGS) -fPIC -DGITPORT_SHARED -DGITPORT_BUILDING $(SHARED_FLAGS) $(LIB_SRCS) -o $@

single-header: $(DIST_HDR)

$(DIST_HDR): $(LIB_SRCS) include/gitport/*.h src/internal/*.h tools/amalgamate.py
	$(PYTHON) tools/amalgamate.py $(DIST_HDR)

$(BUILD_DIR)/tests/%: tests/%.c $(SAN_LIB) tests/test_framework.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_COMMON) -g $(SAN_FLAGS) -Itests $< $(SAN_LIB) -o $@

test-single-header: $(DIST_HDR)
	@mkdir -p $(BUILD_DIR)/tests
	$(CC) -std=c99 -Wall -Wextra -Werror -pedantic -g $(SAN_FLAGS) -Idist -Itests tests/test_single_header.c -o $(BUILD_DIR)/tests/test_single_header_c
	./$(BUILD_DIR)/tests/test_single_header_c
	$(CXX) -std=c++11 -Wall -Wextra -Werror -pedantic -g $(SAN_FLAGS) -Idist -Itests -x c++ tests/test_single_header.c -o $(BUILD_DIR)/tests/test_single_header_cpp
	./$(BUILD_DIR)/tests/test_single_header_cpp

test: $(TEST_BINS) test-single-header
	@for t in $(TEST_BINS); do \
		echo "=== Running $$t ==="; \
		./$$t || exit 1; \
	done

docs:
	mdbook build docs

clean:
	rm -rf $(BUILD_DIR) docs/book
