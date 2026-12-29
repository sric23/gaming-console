#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 9
#define BOX 3
#define LINE_BUF 256

/* ---------- Sudoko Generator ---------- */

/* Print board with row/col indices and clear 3x3 box separators */
void print_board_with_indices(int board[N][N]) {
    /* column header */
    printf("     ");
    for (int c = 0; c < N; ++c) {
        printf(" %d ", c);
        if ((c + 1) % BOX == 0 && c != N - 1) printf("  ");
    }
    printf("\n");

    /* top border */
    printf("   +");
    for (int c = 0; c < N; ++c) {
        printf("---");
        if ((c + 1) % BOX == 0) printf("+");
        else printf("-");
    }
    printf("\n");

    for (int r = 0; r < N; ++r) {
        /* row index */
        printf(" %d |", r);
        /* row cells */
        for (int c = 0; c < N; ++c) {
            if (board[r][c] == 0) printf(" . ");
            else printf(" %d ", board[r][c]);
            /* vertical box separator */
            if ((c + 1) % BOX == 0) printf("|");
            else printf("|");
        }
        printf("\n");

        /* horizontal box separator after every BOX rows */
        if ((r + 1) % BOX == 0) {
            printf("   +");
            for (int c = 0; c < N; ++c) {
                printf("---");
                if ((c + 1) % BOX == 0) printf("+");
                else printf("-");
            }
            printf("\n");
        } else {
            /* thin divider between rows (optional) */
            printf("   |");
            for (int c = 0; c < N; ++c) {
                printf("---");
                if ((c + 1) % BOX == 0) printf("|");
                else printf("|");
            }
            printf("\n");
        }
    }
}

/* Pretty print without indices but with clear box borders */
void print_board_pretty(int board[N][N]) {
    /* top border */
    printf("+");
    for (int c = 0; c < N; ++c) {
        printf("---");
        if ((c + 1) % BOX == 0) printf("+");
        else printf("-");
    }
    printf("\n");

    for (int r = 0; r < N; ++r) {
        printf("|");
        for (int c = 0; c < N; ++c) {
            if (board[r][c] == 0) printf(" . ");
            else printf(" %d ", board[r][c]);
            if ((c + 1) % BOX == 0) printf("|");
            else printf("|");
        }
        printf("\n");

        if ((r + 1) % BOX == 0) {
            printf("+");
            for (int c = 0; c < N; ++c) {
                printf("---");
                if ((c + 1) % BOX == 0) printf("+");
                else printf("-");
            }
            printf("\n");
        } else {
            /* thin divider between rows */
            printf("|");
            for (int c = 0; c < N; ++c) {
                printf("---");
                if ((c + 1) % BOX == 0) printf("|");
                else printf("|");
            }
            printf("\n");
        }
    }
}

void shuffle(int *arr, int len) {
    for (int i = len - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        int tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
    }
}

int used_in_row(int board[N][N], int row, int num) {
    for (int c = 0; c < N; ++c) if (board[row][c] == num) return 1;
    return 0;
}
int used_in_col(int board[N][N], int col, int num) {
    for (int r = 0; r < N; ++r) if (board[r][col] == num) return 1;
    return 0;
}
int used_in_box(int board[N][N], int boxStartRow, int boxStartCol, int num) {
    for (int r = 0; r < BOX; ++r)
        for (int c = 0; c < BOX; ++c)
            if (board[boxStartRow + r][boxStartCol + c] == num) return 1;
    return 0;
}
int is_safe(int board[N][N], int row, int col, int num) {
    return !used_in_row(board, row, num)
        && !used_in_col(board, col, num)
        && !used_in_box(board, row - row % BOX, col - col % BOX, num);
}

int find_empty(int board[N][N], int *r_out, int *c_out) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (board[r][c] == 0) { *r_out = r; *c_out = c; return 1; }
    return 0;
}

int solve_backtrack(int board[N][N]) {
    int row, col;
    if (!find_empty(board, &row, &col)) return 1;
    for (int num = 1; num <= N; ++num) {
        if (is_safe(board, row, col, num)) {
            board[row][col] = num;
            if (solve_backtrack(board)) return 1;
            board[row][col] = 0;
        }
    }
    return 0;
}

int fill_board_randomized(int board[N][N]) {
    int row, col;
    if (!find_empty(board, &row, &col)) return 1;
    int nums[N];
    for (int i = 0; i < N; ++i) nums[i] = i + 1;
    shuffle(nums, N);
    for (int i = 0; i < N; ++i) {
        int num = nums[i];
        if (is_safe(board, row, col, num)) {
            board[row][col] = num;
            if (fill_board_randomized(board)) return 1;
            board[row][col] = 0;
        }
    }
    return 0;
}

int count_solutions_limit(int board[N][N], int limit) {
    int row, col;
    if (!find_empty(board, &row, &col)) return 1;
    int total = 0;
    for (int num = 1; num <= N; ++num) {
        if (is_safe(board, row, col, num)) {
            board[row][col] = num;
            int cnt = count_solutions_limit(board, limit);
            total += cnt;
            board[row][col] = 0;
            if (total >= limit) return total;
        }
    }
    return total;
}

void generate_full_board(int board[N][N]) {
    for (int r = 0; r < N; ++r) for (int c = 0; c < N; ++c) board[r][c] = 0;
    fill_board_randomized(board);
}

void copy_board(int src[N][N], int dst[N][N]) {
    for (int r = 0; r < N; ++r) for (int c = 0; c < N; ++c) dst[r][c] = src[r][c];
}

void make_puzzle_keep_unique(int full[N][N], int puzzle[N][N], int clues_target) {
    copy_board(full, puzzle);
    int cells[N*N];
    for (int i = 0; i < N*N; ++i) cells[i] = i;
    shuffle(cells, N*N);

    int current_clues = N*N;
    if (clues_target < 17) clues_target = 17;
    if (clues_target > N*N) clues_target = N*N;

    for (int i = 0; i < N*N && current_clues > clues_target; ++i) {
        int idx = cells[i];
        int r = idx / N;
        int c = idx % N;
        int backup = puzzle[r][c];
        puzzle[r][c] = 0;

        int board_copy[N][N];
        copy_board(puzzle, board_copy);
        int sols = count_solutions_limit(board_copy, 2);
        if (sols != 1) {
            puzzle[r][c] = backup;
        } else {
            current_clues--;
        }
    }
}

/* ---------- Game logic & interaction ---------- */

int board_complete(int board[N][N]) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (board[r][c] == 0) return 0;
    return 1;
}

int boards_equal(int a[N][N], int b[N][N]) {
    for (int r = 0; r < N; ++r)
        for (int c = 0; c < N; ++c)
            if (a[r][c] != b[r][c]) return 0;
    return 1;
}

void show_help() {
    printf("\nCommands (type and press Enter):\n");
    printf("  set R C V    : place value V (1..9) at row R, col C  (e.g. set 0 4 7)\n");
    printf("  clear R C    : clear cell at row R, col C\n");
    printf("  hint         : fills one empty cell correctly\n");
    printf("  show         : reveal the full solution and end game\n");
    printf("  print        : prints the current board (with indices)\n");
    printf("  help         : show this help\n");
    printf("  quit         : exit without revealing solution\n");
    printf("\nNote: You cannot change the original clues.\n\n");
}

/* find one empty cell and fill it with corresponding solution value */
int give_hint(int puzzle[N][N], int solution[N][N], int fixed[N][N]) {
    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            if (puzzle[r][c] == 0) {
                puzzle[r][c] = solution[r][c];
                if (fixed) fixed[r][c] = 1; // mark as now filled (optional)
                return 1;
            }
        }
    }
    return 0;
}

int main(void) {
    srand((unsigned)time(NULL));

    int full[N][N], puzzle[N][N], game[N][N], fixed[N][N];
    const char *difficulty = "medium"; // change to "easy", "hard", or numeric string for clues
    int clues_target = 34; // default; you may adjust or let difficulty choose
    /* Use difficulty mapping (simple) */
    if (strcmp(difficulty, "easy") == 0) clues_target = 42 + (rand() % 8);
    else if (strcmp(difficulty, "hard") == 0) clues_target = 28 + (rand() % 4);
    else clues_target = 32 + (rand() % 6); // medium-ish

    generate_full_board(full);
    copy_board(full, puzzle);
    make_puzzle_keep_unique(full, puzzle, clues_target);

    /* Initialize game board and fixed mask (1 = original clue cannot be changed) */
    for (int r = 0; r < N; ++r) for (int c = 0; c < N; ++c) {
        game[r][c] = puzzle[r][c];
        fixed[r][c] = (puzzle[r][c] != 0) ? 1 : 0;
    }

    printf("\nWelcome to Sudoku (C)! Fill the board so it matches the solution.\n");
    printf("Type 'help' for commands. Good luck!\n\n");

    print_board_with_indices(game);

    char line[LINE_BUF];
    show_help();

    while (1) {
        printf("\n> ");
        if (!fgets(line, sizeof(line), stdin)) break;
        /* remove trailing newline */
        line[strcspn(line, "\n")] = 0;

        /* tokenize the input line */
        char *saveptr;
        char *token = strtok_r(line, " \t", &saveptr);
        if (!token) continue;

        if (strcmp(token, "set") == 0) {
            char *s1 = strtok_r(NULL, " \t", &saveptr);
            char *s2 = strtok_r(NULL, " \t", &saveptr);
            char *s3 = strtok_r(NULL, " \t", &saveptr);
            if (!s1 || !s2 || !s3) {
                printf("Usage: set R C V   (example: set 0 4 7)\n");
                continue;
            }
            int a = atoi(s1), b = atoi(s2), v = atoi(s3);
            if (a < 0 || a >= N || b < 0 || b >= N || v < 1 || v > 9) {
                printf("Invalid indices or value. Rows/cols: 0..8, value: 1..9.\n");
                continue;
            }
            if (fixed[a][b]) {
                printf("Cell (%d,%d) is an original clue and cannot be changed.\n", a, b);
                continue;
            }
            int old = game[a][b];
            game[a][b] = 0;
            if (!is_safe(game, a, b, v)) {
                printf("Move violates Sudoku rules (conflict in row/col/box). Try another value.\n");
                game[a][b] = old;
                continue;
            }
            game[a][b] = v;
            printf("Placed %d at (%d,%d).\n", v, a, b);
            print_board_with_indices(game);
        }
        else if (strcmp(token, "clear") == 0) {
            char *s1 = strtok_r(NULL, " \t", &saveptr);
            char *s2 = strtok_r(NULL, " \t", &saveptr);
            if (!s1 || !s2) {
                printf("Usage: clear R C   (example: clear 0 4)\n");
                continue;
            }
            int a = atoi(s1), b = atoi(s2);
            if (a < 0 || a >= N || b < 0 || b >= N) {
                printf("Invalid indices. Rows/cols: 0..8.\n");
                continue;
            }
            if (fixed[a][b]) {
                printf("Cell (%d,%d) is an original clue and cannot be cleared.\n", a, b);
                continue;
            }
            game[a][b] = 0;
            printf("Cleared (%d,%d).\n", a, b);
            print_board_with_indices(game);
        }
        else if (strcmp(token, "hint") == 0) {
            if (give_hint(game, full, fixed)) {
                printf("Hint provided (one cell filled).\n");
                print_board_with_indices(game);
            } else {
                printf("No empty cells to hint.\n");
            }
        }
        else if (strcmp(token, "show") == 0) {
            printf("\nSolution (revealed):\n\n");
            print_board_pretty(full);
            printf("\nThanks for playing!\n");
            break;
        }
        else if (strcmp(token, "print") == 0) {
            print_board_with_indices(game);
        }
        else if (strcmp(token, "help") == 0) {
            show_help();
        }
        else if (strcmp(token, "quit") == 0) {
            printf("Quit. Goodbye!\n");
            break;
        }
        else {
            printf("Unknown command. Type 'help' for list of commands.\n");
        }

        /* After each valid move or command, check for completion */
        if (board_complete(game)) {
            printf("\nBoard filled. Checking solution...\n");
            if (boards_equal(game, full)) {
                printf("Congratulations! Your solution is correct!\n\nFinal solution:\n\n");
                print_board_pretty(full);
                break;
            } else {
                printf("The board is full but does not match the correct solution.\n");
                printf("You may edit incorrect cells. Use 'print' to view board.\n");
            }
        }
    }
    return 0;
}
