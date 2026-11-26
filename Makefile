CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Ibackend/include
LDLIBS = -lncurses

SOURCES = backend/src/main.c \
	backend/src/sac.c \
	backend/src/stock.c \
	backend/src/fichier.c \
	backend/src/statistiques.c \
	backend/src/ihm.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean

# Compile les modules ; l'édition de liens sera possible quand main.c
# et les interfaces des modules auront été implémentés.
all: $(OBJECTS)

backend/src/%.o: backend/src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJECTS) atelier-sac
