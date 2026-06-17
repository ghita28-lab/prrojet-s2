CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS ?=

APP_TARGET = annule_reservation
TEST_TARGET = tests/test_app

APP_SOURCES = src/main.c src/app.c src/json_utils.c src/repository.c src/sqlite3.c src/ai_client.c
TEST_SOURCES = tests/test_app.c src/app.c src/json_utils.c src/repository.c src/sqlite3.c src/ai_client.c

.PHONY: all clean run test

all: $(APP_TARGET) $(TEST_TARGET)

$(APP_TARGET): $(APP_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(APP_SOURCES) $(LDFLAGS)

$(TEST_TARGET): $(TEST_SOURCES)
	$(CC) $(CFLAGS) -o $@ $(TEST_SOURCES) $(LDFLAGS)

run: $(APP_TARGET)
	./$(APP_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(APP_TARGET) $(TEST_TARGET) *.o src/*.o tests/*.o
