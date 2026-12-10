# Double-slit simulation - build file
#
#   make            build the application and run the tests
#   make app        build the application   -> build/double_slit(.exe)
#   make run        build and start the application
#   make test       build and run the unit tests
#   make coverage   run the tests and measure code coverage (gcov)
#   make docs       generate the HTML documentation (Doxygen) -> docs/html
#   make clean      delete everything that was generated
#
# On Windows run these commands from the "MSYS2 UCRT64" terminal.

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -O2 -Imaths -Iservices
COVFLAGS = -std=c99 -Wall -Wextra -O0 --coverage -Imaths -Iservices -Itests

LOGIC_SRC = $(wildcard maths/*.c) $(wildcard services/*.c)
TEST_SRC  = $(wildcard tests/*.c)
GUI_SRC   = $(wildcard gui/*.c)

ifeq ($(OS),Windows_NT)
    EXE      = .exe
    GUI_LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
else
    EXE      =
    GUI_LIBS = -lraylib -lGL -lpthread -ldl -lrt -lX11
endif

APP   = build/double_slit$(EXE)
TESTS = build/run_tests$(EXE)

.PHONY: all app run test coverage docs clean

all: app test

build:
	mkdir -p build

app: $(APP)

$(APP): $(LOGIC_SRC) $(GUI_SRC) | build
	$(CC) $(CFLAGS) -Igui $^ -o $@ $(GUI_LIBS) -lm

run: $(APP)
	./$(APP)

test: $(TESTS)
	./$(TESTS)

$(TESTS): $(LOGIC_SRC) $(TEST_SRC) | build
	$(CC) $(CFLAGS) -Itests $^ -o $@ -lm

# Coverage is measured on the logic (maths + services); the GUI layer only draws.
coverage: | build
	rm -rf build/cov
	mkdir -p build/cov
	for f in $(LOGIC_SRC) $(TEST_SRC); do \
	    $(CC) $(COVFLAGS) -c $$f -o build/cov/$$(basename $$f .c).o || exit 1; \
	done
	$(CC) --coverage build/cov/*.o -o build/cov/run_tests$(EXE) -lm
	./build/cov/run_tests$(EXE)
	gcov -o build/cov $(LOGIC_SRC) | tee build/cov/summary.txt
	mv *.gcov build/cov/

docs:
	doxygen Doxyfile

clean:
	rm -rf build docs/html *.gcov
