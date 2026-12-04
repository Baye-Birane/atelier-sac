CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Ibackend/include
LDLIBS = -lncursesw

SOURCES = backend/src/main.c \
	backend/src/sac.c \
	backend/src/stock.c \
	backend/src/fichier.c \
	backend/src/statistiques.c \
	backend/src/ihm.c
OBJECTS = $(SOURCES:.c=.o)
TARGET = atelier-sac

.PHONY: all clean

ifeq ($(OS),Windows_NT)
RM = cmd /C del /Q
CLEAN_FILES = $(subst /,\,$(OBJECTS)) atelier-sac.exe
else
RM = rm -f
CLEAN_FILES = $(OBJECTS) atelier-sac
endif

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDLIBS)

backend/src/%.o: backend/src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	-$(RM) $(CLEAN_FILES)
