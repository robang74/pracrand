#
# (c) 2026, Roberto A. Foglietta <roberto.foglietta@gmail.com>, MIT license
#

# Variabili di compilazione
CXX      ?= $(CCPREFIX)g++
CXXFLAGS  = -O3 -g0 -s -I include -pthread -std=gnu++11 $(CCSYSROOT)
CXXFLAGS += -ffunction-sections -fdata-sections -fno-exceptions # -flto
CXXFLAGS += -Wno-format-zero-length
LDFLAGS  += -Wl,--gc-sections -fno-exceptions # -static # -flto
AR       ?= $(CCPREFIX)gcc-ar
NM       ?= $(CCPREFIX)gcc-nm
RANLIB   ?= $(CCPREFIX)gcc-ranlib
STRIP    ?= $(CCPREFIX)strip
ARFLAGS  := rcs

# Target finali
LIB_NAME := libPractRand.a
BINS     := RNG_test RNG_benchmark RNG_output

# Sorgenti della libreria
LIB_SRCS := $(wildcard src/*.cpp) \
            $(wildcard src/RNGs/*.cpp) \
            $(wildcard src/RNGs/other/*.cpp)

# Trasforma i .cpp in .o
LIB_OBJS := $(LIB_SRCS:.cpp=.o)

# Sorgenti dei tools (binari eseguibili)
BIN_SRCS := $(patsubst %, tools/%.cpp, $(BINS))

# Trasforma i .cpp in .o
BIN_OBJS := $(TOOLS_OBJS:.cpp=.o)

# --- Regole Principali ---

.PHONY: all clean veryclean distclean

all: $(LIB_NAME) $(BINS)
	@echo "Build completed."
	@du -ks $(LIB_NAME) $(BINS) | sort -n
	@echo

# Regola per la libreria statica
$(LIB_NAME): $(LIB_OBJS)
	$(AR) $(ARFLAGS) $@ $^

# Regola generica per compilare i .cpp in .o
%.o: %.cpp
	$(CXX) -c $< -o $@ $(CXXFLAGS)

# Regole per gli eseguibili
$(BINS): %: tools/%.cpp $(LIB_NAME)
	$(CXX) -o $@ $< $(CXXFLAGS) $(LIB_NAME) $(LDFLAGS)

static:
	make -j$$(nproc) RNG_test LDFLAGS="-static -flto" EXTRA_CXXFLAGS="-flto"

wasm:
	make -j$$(nproc) RNG_test.wasm

../zig/zig:
	make -C ../zig unpack

RNG_test.wasm: ../zig/zig
	make RNG_test CCPREFIX="wasm-" CXX="$$PWD/../zig/zig c++ -target wasm32-wasi -I/usr/include/x86_64-linux-gnu" EXTRA_CXXFLAGS="-U_REENTRANT" AR="$$PWD/../zig/zig ar" RANLIB="$$PWD/../zig/zig ranlib" LDFLAGS="-lc++abi"
	wasm-opt -Oz RNG_test -o $@ --enable-bulk-memory --enable-sign-ext --enable-nontrapping-float-to-int
	rm -f RNG_test

# Pulizia dei file generati
clean:
	rm -f $(LIB_OBJS) $(BIN_OBJS)

veryclean: clean
	rm -f $(LIB_NAME)

distclean: veryclean
	rm -f $(BINS) RNG_test.wasm
