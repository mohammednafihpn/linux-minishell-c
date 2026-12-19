SRC := $(wildcard *.c)
OBJ := $(patsubst %.c, %.o, $(SRC))

msh: $(OBJ)
	gcc -o $@ $^

clean:
	rm -f *.o msh