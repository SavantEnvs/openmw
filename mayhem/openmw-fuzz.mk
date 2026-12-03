# Builds the file-format parsers of OpenMW's `components` library (and the esmtool record code the
# ESM harnesses reuse) into one static library, for the fuzz harnesses and for the unit tests that
# cover the same code. Driven by mayhem/build.sh:  make -f mayhem/openmw-fuzz.mk OUT=<dir> FLAGS="..."
# Incremental (per-object dependency files), so re-running build.sh only rebuilds what changed.
OUT ?= mayhem/build-fuzz
FLAGS ?=
CXX ?= clang++

LIB_SRCS := $(wildcard components/nif/*.cpp components/bgsm/*.cpp components/spt/*.cpp \
	components/bsa/*.cpp components/esm3/*.cpp components/esm4/*.cpp) \
	$(filter-out components/esm/luascripts.cpp,$(wildcard components/esm/*.cpp)) \
	components/toutf8/toutf8.cpp components/debug/debuglog.cpp \
	components/files/constrainedfilestreambuf.cpp components/files/openfile.cpp \
	components/files/conversion.cpp components/files/hash.cpp components/files/binarystream.cpp extern/smhasher/MurmurHash3.cpp \
	components/misc/compression.cpp components/platform/fileposix.cpp components/vfs/manager.cpp \
	components/misc/messageformatparser.cpp components/settings/parser.cpp \
	apps/esmtool/record.cpp apps/esmtool/labels.cpp apps/esmtool/tes4.cpp \
	$(wildcard components/compiler/*.cpp) $(wildcard components/interpreter/*.cpp) \
	components/nifbullet/bulletnifloader.cpp components/resource/bulletshape.cpp \
	components/fx/lexer.cpp components/l10n/messagebundles.cpp components/lua/yamlloader.cpp \
	components/detournavigator/serialization.cpp components/detournavigator/preparednavmeshdata.cpp \
	components/detournavigator/recast.cpp

# Upstream's own compile definitions for these sources (top-level CMakeLists.txt).
DEFS := -DGLM_FORCE_CTOR_INIT -D__STDC_CONSTANT_MACROS
INCS := -I. -Iextern -Iextern/Base64 -Iextern/smhasher/include -Iextern/smhasher/include/smhasher -I/usr/include/bullet \
	-Iextern/sol3 -Iextern/sol_config -I/usr/include/luajit-2.1 -I/usr/include/recastnavigation
CXXFLAGS_ALL := -std=c++20 $(DEFS) $(INCS) $(FLAGS) -MMD -MP

LIB_OBJS := $(patsubst %.cpp,$(OUT)/obj/%.o,$(LIB_SRCS))
LIB := $(OUT)/libopenmw-parsers.a
.PHONY: all tests

# Upstream's unit tests for these parsers (apps/components_tests), linked by `make ... tests`.
TEST_SRCS := apps/components_tests/bsa/testbsafile.cpp apps/components_tests/bsa/testcompressedbsafile.cpp \
	apps/components_tests/esm/testfixedstring.cpp apps/components_tests/esm/testgameformat.cpp \
	apps/components_tests/esm/testrefid.cpp apps/components_tests/esm/variant.cpp \
	apps/components_tests/esm3/testesmreader.cpp apps/components_tests/esm3/testesmwriter.cpp \
	apps/components_tests/esm3/testinfoorder.cpp \
	apps/components_tests/esm3/testcstringids.cpp apps/components_tests/toutf8/toutf8.cpp \
	apps/openmw_tests/mwscript/testscripts.cpp apps/components_tests/settings/parser.cpp \
	apps/components_tests/fx/lexer.cpp apps/components_tests/lua/testyaml.cpp \
	mayhem/test_main.cpp
TEST_OBJS := $(patsubst %.cpp,$(OUT)/obj/%.o,$(TEST_SRCS))
SRCDIR ?= $(CURDIR)
LIBS ?=
$(TEST_OBJS): CXXFLAGS_ALL += -DOPENMW_PROJECT_SOURCE_DIR='"$(SRCDIR)"'

all: $(LIB)

tests: $(OUT)/components-tests

$(OUT)/components-tests: $(TEST_OBJS) $(LIB)
	$(CXX) $(FLAGS) $(TEST_OBJS) $(LIB) -lgmock -lgtest $(LIBS) -o $@

$(LIB): $(LIB_OBJS)
	rm -f $@
	ar rcs $@ $^

$(OUT)/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS_ALL) -c $< -o $@

-include $(LIB_OBJS:.o=.d) $(TEST_OBJS:.o=.d)
