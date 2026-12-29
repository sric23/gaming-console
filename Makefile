all: wordle snake sudoku type game
	echo "Build complete! Run with ./game"

wordle: wordle.c
	gcc wordle.c -o wordle

snake: snake.c
	gcc snake.c -o snake -lncurses

sudoku: sudoku.c
	gcc sudoku.c -o sudoku

game: game.c
	gcc game.c -o game

type: type.c
	gcc type.c -o type -lncurses

clean:
	rm -f wordle snake sudoku type game
	echo "Cleaned."