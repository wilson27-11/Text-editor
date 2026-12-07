SRC := $(wildcard *.c)
OBJ := $(SRC:.c=.o)

./text_editor : $(OBJ)
	gcc -o $@ $^

clean:
	rm -f *.o ./text_editor
