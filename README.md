🎮 Gaming Console – Mini Game Launcher

This project is a simple terminal-based gaming console written in C.
The user can choose between Wordle, Snake, Sudoku and Type Speed, and the selected game will run immediately.

The main launcher file is game.c, which displays the menu and executes the chosen game.

📂 Project Structure
├── game.c           # Main menu / gaming console
├── wordle.c         # Wordle game
├── snake.c          # Snake game (uses ncurses)
├── sudoku.c         # Sudoku game
├── type.c           # Type Speed game
└── Makefile         # Build script

⚙️ Compilation

You compile everything using:

make

This builds the following executables:
1. wordle
2. snake
3. sudoku
4. type
5. game (from game.c)

▶️ How to Run
After compiling, run the gaming console:

./game

You will see the following display:

===== ACCOUNT SYSTEM =====
1. Login
2. Sign Up
Enter choice:

Enter your choice and you can create your new gaming account or login to your existing account.

For Account Creation:
1. You can choose your username and create a secured password for your account.

For Login:
1. Enter your username and password that is securely hidden.
2. There are given 3 attempts for entering the password to an account correctly failing which the gaming console exits and has to be run again in order to continue.

Upon a successful login, the player can see the Gaming Console Menu page where the user has access to four different games in his account

The following display is shown:

====Gaming Console====
1. Wordle
2. Snake
3. Sudoko
4. Type Speed
5. Exit
Enter a number (1-5):

Enter your choice of the game and the selected game is run instantaneously.
If choice 5 i.e, Exit is chosen, the gaming console exits and the program has to be run again.


🧩 Dependencies

Snake and Type require an extra library:
ncurses (for Snake and Type Speed)
Install it on Linux:
sudo apt install libncurses-dev