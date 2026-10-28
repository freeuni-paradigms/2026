export GL_LIB_PATH ?= $(CURDIR)/../../gl
export OUT_DIR ?= $(CURDIR)

include $(GL_LIB_PATH)/makefile_base

.DEFAULT_GOAL := vector_hashset_lib

GL_INCLUDE := -I$(GL_LIB_PATH)/..
override CFLAGS += $(GL_INCLUDE) -Wall -Werror -Wpointer-arith
GL_CFLAGS := $(filter-out -std=% -Wall -Werror -Wpointer-arith,$(CFLAGS)) \
	$(GL_INCLUDE) -Wall -std=gnu99 -Werror

CORE_OBJECTS := \
	$(OUTDIR)/vector.o \
	$(OUTDIR)/hashset.o

LUNIT_OBJECTS := \
	$(OUTDIR)/lunit.o \
	$(OUTDIR)/cmp.o \
	$(OUTDIR)/list.o

MEMORY_OUTDIR := $(OUTDIR)/.memory-tests
MEMORY_SANITIZER_FLAGS := -fsanitize=address -fno-omit-frame-pointer -g

$(CORE_OBJECTS) $(OUTDIR)/tests.o: | $(OUTDIR)

$(OUTDIR):
	mkdir -p $@

.PHONY: vector_hashset_lib run_tests run_memory_tests clean_vector_hashset

clean: clean_vector_hashset

clean_vector_hashset:
	rm -rvf $(OUTDIR)/run_tests $(OUTDIR)/tests.o $(MEMORY_OUTDIR)

vector_hashset_lib: $(CORE_OBJECTS)

run_tests: vector_hashset_lib $(OUTDIR)/tests.o
	$(MAKE) -C $(GL_LIB_PATH)/lunit OUT_DIR=$(OUTDIR) \
		CFLAGS="$(GL_CFLAGS)" lunit
	$(CC) $(LDFLAGS) $(OUTDIR)/tests.o $(CORE_OBJECTS) \
		$(LUNIT_OBJECTS) -o $(OUTDIR)/$@

run_memory_tests:
	mkdir -p $(MEMORY_OUTDIR)
	$(MAKE) OUT_DIR=$(MEMORY_OUTDIR) \
		CFLAGS="$(CFLAGS) $(MEMORY_SANITIZER_FLAGS)" \
		LDFLAGS="$(LDFLAGS) $(MEMORY_SANITIZER_FLAGS)" run_tests
	ASAN_OPTIONS="$${ASAN_OPTIONS:-detect_leaks=1}" \
		$(MEMORY_OUTDIR)/run_tests

$(OUTDIR)/vector.o: vector.h
$(OUTDIR)/hashset.o: hashset.h vector.h
$(OUTDIR)/tests.o: tests.cc hashset.h vector.h $(GL_LIB_PATH)/lunit/lunit.h \
	$(GL_LIB_PATH)/lunit/asserts.h $(GL_LIB_PATH)/lunit/cmp.h
	$(CC) $(CFLAGS) -x c -c $< -o $@

$(OUTDIR)/%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
