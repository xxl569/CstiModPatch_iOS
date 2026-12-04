SDK := $(shell xcrun --sdk iphoneos --show-sdk-path)
CXX := xcrun --sdk iphoneos clang++
CC  := xcrun --sdk iphoneos clang

TARGET := build/CstiModPatch.dylib
INSTALL_NAME := @rpath/CstiModPatch.dylib

CXXFLAGS := -arch arm64 -isysroot $(SDK) -mios-version-min=15.0 \
            -std=c++17 -O2 -Wall -Wextra -Werror \
            -fvisibility=hidden -fno-rtti

ASFLAGS  := -arch arm64 -isysroot $(SDK) -mios-version-min=15.0

LDFLAGS  := -arch arm64 -isysroot $(SDK) -mios-version-min=15.0 \
            -dynamiclib -install_name $(INSTALL_NAME) \
            -framework Foundation

CPP_SRCS := src/il2cpp_api.cpp \
            src/format_utils.cpp \
            src/mod_cstihand.cpp \
            src/mod_prefab.cpp \
            src/mod_tooltip.cpp \
            src/mod_card.cpp \
            src/mod_stat.cpp \
            src/mod_action.cpp \
            src/mod_blueprint.cpp \
            src/entry.cpp

ASM_SRCS := src/trampoline_arm64.S

OBJS := $(patsubst src/%.cpp,build/%.o,$(CPP_SRCS)) \
        $(patsubst src/%.S,build/%.o,$(ASM_SRCS))

.PHONY: all clean

all: $(TARGET)

build:
	mkdir -p build

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/%.o: src/%.S | build
	$(CC) $(ASFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@
	xcrun strip -x $@
	otool -L $@
	lipo -info $@

clean:
	rm -rf build
