CC	=	gcc

CFLAGS  =	-Wall -Wextra -Werror -Iinclude
LDFLAGS =	-lSDL2

SRC     =	src/main/main.c	\
			src/chip8/chip8.c	\

OBJ     =	$(SRC:.c=.o)

TARGET	=	chip8

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(OBJ)

fclean:
	rm -f $(OBJ) $(TARGET)

re: fclean all