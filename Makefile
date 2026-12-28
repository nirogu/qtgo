APP := qtgo
QT := Qt6Widgets
qt_cflags = $(patsubst -I%,-isystem %,$(shell pkg-config --cflags $(1)))
PREFIX ?= /usr/local
CXXFLAGS ?= -O2
WERROR ?= 1
FLAGS := -std=c++20 -fPIC -Wall -Wextra -Wpedantic
ifeq ($(WERROR),1)
FLAGS += -Werror
endif

BIN := $(DESTDIR)$(PREFIX)/bin/$(APP)
DESKTOP := $(DESTDIR)$(PREFIX)/share/applications/$(APP).desktop
ICON := $(DESTDIR)$(PREFIX)/share/icons/hicolor/scalable/apps/$(APP).svg

METAINFO := io.github.nirogu.qtgo.metainfo.xml
METAINFO_DEST := $(DESTDIR)$(PREFIX)/share/metainfo/$(METAINFO)
MANPAGE := $(DESTDIR)$(PREFIX)/share/man/man6/$(APP).6
LICENSE_DEST := $(DESTDIR)$(PREFIX)/share/licenses/$(APP)/LICENSE

HEADERS := $(wildcard src/*.hpp)
TEST_HEADERS := $(wildcard tests/*.hpp)
FORMAT_FILES := $(HEADERS) $(TEST_HEADERS) $(wildcard src/*.cpp tests/*.cpp)
CLANG_FORMAT ?= clang-format
export COVERAGE_MIN ?= 80

$(APP): src/main.cpp $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) $(call qt_cflags,$(QT)) \
	    $< $(LDFLAGS) -o $@ $(shell pkg-config --libs $(QT)) $(LDLIBS)

TEST_QT = Qt6Core
tests/widgets: TEST_QT = $(QT)

tests/%: tests/%.cpp $(TEST_HEADERS) $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(FLAGS) -Isrc -UNDEBUG $(call qt_cflags,$(TEST_QT)) \
	    $< $(LDFLAGS) -o $@ $(shell pkg-config --libs $(TEST_QT)) $(LDLIBS)

check-unit: tests/tests
	./tests/tests

check-integration: tests/integration
	./tests/integration

check-widgets: tests/widgets
	QT_QPA_PLATFORM=offscreen ./tests/widgets

check: $(APP) check-unit check-integration check-widgets

format:
	$(CLANG_FORMAT) -i $(FORMAT_FILES)

format-check:
	$(CLANG_FORMAT) --dry-run --Werror $(FORMAT_FILES)

lint:
	clang-tidy src/main.cpp tests/*.cpp -- $(CPPFLAGS) $(CXXFLAGS) -std=c++20 -fPIC -Isrc $(call qt_cflags,$(QT))

# Compare LLVM's unrounded project totals, not the displayed percentages.
COVERAGE_CHECK = \
	(env.COVERAGE_MIN | tonumber) as $$min | \
	if ($$min >= 0 and $$min <= 100) then .data[0].totals \
	else error("COVERAGE_MIN must be between 0 and 100") end | \
	[("lines", "functions", "branches", "regions") as $$key | \
	    .[$$key].percent as $$pct | \
	    if ($$pct | type) != "number" then error("Missing coverage for \($$key)") \
	    elif $$pct < $$min then "\($$key) coverage \($$pct)% is below \($$min)%" \
	    else empty end] | \
	if length > 0 then error(join("\n")) else "Coverage meets the \($$min)% minimum." end

# Reuse check without mixing instrumented binaries with normal builds.
coverage:
	$(RM) -r build/coverage
	mkdir -p build/coverage/work/tests
	cp -r Makefile src build/coverage/work/
	cp tests/*.cpp tests/*.hpp build/coverage/work/tests/
	echo 'src:src/*' > build/coverage/work/coverage.list
	LLVM_PROFILE_FILE='%p.profraw' $(MAKE) -C build/coverage/work WERROR=0 CXX=clang++ \
		CXXFLAGS='-O0 -g -fprofile-instr-generate -fcoverage-mapping -fprofile-list=coverage.list' check
	cd build/coverage/work && llvm-profdata merge -sparse *.profraw -o coverage.profdata
	cd build/coverage/work && llvm-cov report $(APP) -instr-profile=coverage.profdata -sources src > ../summary.txt
	cd build/coverage/work && llvm-cov show -format=html -show-branches=count $(APP) \
		-instr-profile=coverage.profdata -sources src > ../coverage.html
	cd build/coverage/work && llvm-cov export -summary-only $(APP) \
		-instr-profile=coverage.profdata -sources src > ../summary.json
	$(RM) -r build/coverage/work
	cat build/coverage/summary.txt
	@jq -er '$(COVERAGE_CHECK)' build/coverage/summary.json

install: $(APP)
	install -Dm755 $(APP) "$(BIN)"
	install -Dm644 desktop/$(APP).desktop "$(DESKTOP)"
	install -Dm644 desktop/$(APP).svg "$(ICON)"
	install -Dm644 desktop/$(METAINFO) "$(METAINFO_DEST)"
	install -Dm644 docs/$(APP).6 "$(MANPAGE)"
	install -Dm644 LICENSE "$(LICENSE_DEST)"

uninstall:
	$(RM) "$(BIN)" "$(DESKTOP)" "$(ICON)" "$(METAINFO_DEST)" "$(MANPAGE)" "$(LICENSE_DEST)"

clean:
	$(RM) $(APP) tests/tests tests/integration tests/widgets
	$(RM) -r build/coverage

distclean: clean
	$(RM) arch/$(APP).tar arch/$(APP)-*.pkg.tar.* arch/$(APP)-*.src.tar.*
	$(RM) -r arch/src arch/pkg

dist: export LC_ALL := C
dist:
	tar --format=gnu --mtime=@0 --owner=0 --group=0 --mode=644 -cf arch/$(APP).tar \
	    Makefile LICENSE docs/$(APP).6 .clang-format .clang-tidy src/*.cpp src/*.hpp tests/*.cpp tests/*.hpp desktop/$(APP).desktop desktop/$(APP).svg desktop/$(METAINFO)

.PHONY: format format-check lint coverage install uninstall clean dist distclean check check-unit check-integration check-widgets
