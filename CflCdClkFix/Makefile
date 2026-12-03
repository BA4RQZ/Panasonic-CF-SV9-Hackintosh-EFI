SDK       := $(shell xcrun --show-sdk-path)
CXX       := clang++
BUILD_DIR := build
KEXT      := $(BUILD_DIR)/CflCdClkFix.kext
BINARY    := $(KEXT)/Contents/MacOS/CflCdClkFix

CXXFLAGS  := -arch x86_64 \
             -std=c++14 \
             -O2 \
             -Wall -Wextra \
             -mkernel -fapple-kext \
             -fno-builtin -fno-common -fno-exceptions -fno-rtti \
             -mmacosx-version-min=13.3 \
             -isysroot $(SDK) \
             -I$(SDK)/System/Library/Frameworks/Kernel.framework/Headers \
             -DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT \
             -DEXPORT='__attribute__((visibility("default")))'

LDFLAGS   := -arch x86_64 \
             -Xlinker -kext \
             -nostdlib \
             -isysroot $(SDK) \
             -mmacosx-version-min=13.3 \
             -lkmodc++ -lkmod

.PHONY: all clean

all: $(KEXT)

$(BUILD_DIR)/CflCdClkFix.o: CflCdClkFix.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(KEXT): $(BUILD_DIR)/CflCdClkFix.o Info.plist
	@mkdir -p $(KEXT)/Contents/MacOS
	$(CXX) $(LDFLAGS) $< -o $(BINARY)
	cp Info.plist $(KEXT)/Contents/Info.plist
	@echo "Built $(KEXT) successfully."

clean:
	rm -rf $(BUILD_DIR)
