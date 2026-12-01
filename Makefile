CXX ?= c++
CPPFLAGS ?= -Isrc
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
LDLIBS = -lbe -ltranslation -ltracker
ICON2ICON ?= icon2icon
RC ?= rc
XRES ?= xres
PACKAGE ?= package

BUILD_DIR = build
TARGET = $(BUILD_DIR)/hdialog
TEST_TARGET = $(BUILD_DIR)/dialog_options_test
ICON_SOURCE = assets/hdialog.svg
ICON_HVIF = $(BUILD_DIR)/hdialog.hvif
RESOURCE_SOURCE = resources/hdialog.rdef
RESOURCE_FILE = $(BUILD_DIR)/hdialog.rsrc
PACKAGE_VERSION = 0.1.0-1
PACKAGE_STAGE = $(BUILD_DIR)/hpkg-stage
SOURCES = src/DialogApplication.cpp src/DialogOptions.cpp \
	src/DialogWindow.cpp src/IconView.cpp src/JsonInput.cpp src/JsonOutput.cpp src/main.cpp
OBJECTS = $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
TEST_OBJECT = $(BUILD_DIR)/DialogOptionsTest.o
DEPENDENCIES = $(OBJECTS:.o=.d) $(TEST_OBJECT:.o=.d)

.PHONY: all clean test hpkg

all: $(TARGET)

$(TARGET): $(OBJECTS) $(RESOURCE_FILE) $(ICON_HVIF)
	$(CXX) $(CXXFLAGS) $(OBJECTS) $(LDLIBS) -o $@
	$(XRES) -o $@ $(RESOURCE_FILE) -a VICN:101:BEOS\:ICON $(ICON_HVIF)

$(ICON_HVIF): $(ICON_SOURCE) | $(BUILD_DIR)
	@command -v $(ICON2ICON) >/dev/null 2>&1 || { \
		echo "error: icon2icon is required (pkgman install hvif_tools)" >&2; \
		exit 1; \
	}
	$(ICON2ICON) $< $@

$(RESOURCE_FILE): $(RESOURCE_SOURCE) | $(BUILD_DIR)
	$(RC) -o $@ $<

$(TEST_TARGET): $(TEST_OBJECT) $(BUILD_DIR)/DialogOptions.o \
	$(BUILD_DIR)/JsonInput.o $(BUILD_DIR)/JsonOutput.o
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TEST_OBJECT): tests/DialogOptionsTest.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

test: $(TEST_TARGET)
	$(TEST_TARGET)

hpkg: $(TARGET)
	@set -eu; \
		triple="$$( $(CXX) -dumpmachine )"; \
		case "$$triple" in \
			x86_64-*-haiku*) arch=x86_64 ;; \
			i[3-6]86-*-haiku*) arch=x86 ;; \
			*) echo "error: unsupported Haiku compiler target: $$triple" >&2; exit 1 ;; \
		esac; \
		stage="$(PACKAGE_STAGE)"; \
		output="$(BUILD_DIR)/hdialog-$(PACKAGE_VERSION)-$$arch.hpkg"; \
		mkdir -p "$$stage/bin" "$$stage/data/licenses"; \
		cp "$(TARGET)" "$$stage/bin/hdialog"; \
		cp LICENSE "$$stage/data/licenses/MIT"; \
		sed -e "s/@VERSION@/$(PACKAGE_VERSION)/g" -e "s/@ARCH@/$$arch/g" \
			resources/PackageInfo.in > "$$stage/.PackageInfo"; \
		$(PACKAGE) create -C "$$stage" "$$output.tmp"; \
		mv "$$output.tmp" "$$output"; \
		echo "Created $$output"

clean:
	rm -f $(TARGET) $(TEST_TARGET) $(OBJECTS) $(TEST_OBJECT) $(DEPENDENCIES) \
		$(ICON_HVIF) $(RESOURCE_FILE)

-include $(DEPENDENCIES)
