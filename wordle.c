#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define WORDLEN 5 
#define MAXWORDS 20000
#define MAXGUESSES 6


#define BG_GREEN  "\x1b[42m"
#define BG_YELLOW "\x1b[43m"
#define BG_GRAY   "\x1b[100m"
#define BG_WHITE  "\x1b[47m"
#define FG_BLACK  "\x1b[30m"
#define FG_WHITE  "\x1b[97m"
#define RESET     "\x1b[0m"

#define CLEAR "clear"

int load_words(const char *filename, char words[][WORDLEN+1], int maxwords) {
    FILE *f = fopen(filename, "r");
    if (!f) return -1;
    char line[128];
    int cnt = 0;
    while (fgets(line, sizeof line, f) && cnt < maxwords) {
        char *p = line;
        while (*p && (*p == ' ' || *p == '\t')) p++;
        int len = 0;
        for (int i = 0; p[i] && p[i] != '\n' && p[i] != '\r'; ++i) {
            if (isalpha((unsigned char)p[i])) {
                if (len < WORDLEN)
                    words[cnt][len++] = tolower((unsigned char)p[i]);
            }
        }
        if (len == WORDLEN) {
            words[cnt][len] = '\0';
            cnt++;
        }
    }
    fclose(f);
    return cnt;
}

int is_valid_word(const char *w, char words[][WORDLEN+1], int nwords) {
    for (int i = 0; i < nwords; ++i)
        if (strcmp(w, words[i]) == 0)
            return 1;
    return 0;
}

void evaluate(const char *guess, const char *answer, int result[WORDLEN]) {
    int freq[26] = {0};
    for (int i = 0; i < WORDLEN; ++i) result[i] = 0;
    for (int i = 0; i < WORDLEN; ++i)
        if (guess[i] != answer[i])
            freq[answer[i] - 'a']++;
    for (int i = 0; i < WORDLEN; ++i)
        if (guess[i] == answer[i])
            result[i] = 2;
    for (int i = 0; i < WORDLEN; ++i)
        if (result[i] == 0) {
            int idx = guess[i] - 'a';
            if (freq[idx] > 0) {
                result[i] = 1;
                freq[idx]--;
            }
        }
}

void print_colored_row(const char *guess, int result[WORDLEN]) {
    for (int i = 0; i < WORDLEN; ++i) {
        const char *bg = BG_WHITE;
        const char *fg = FG_BLACK;
        if (result) {
            if (result[i] == 2) { bg = BG_GREEN; fg = FG_BLACK; }
            else if (result[i] == 1) { bg = BG_YELLOW; fg = FG_BLACK; }
            else { bg = BG_GRAY; fg = FG_WHITE; }
        }
        printf("%s%s %c %s", bg, fg, toupper((unsigned char)guess[i]), RESET);
        if (i < WORDLEN - 1) printf("  ");
    }
    printf("\n\n");
}

void print_empty_row() {
    for (int i = 0; i < WORDLEN; ++i) {
        printf("%s   %s", BG_WHITE, RESET);
        if (i < WORDLEN - 1) printf("  ");
    }
    printf("\n\n");
}



void update_keyboard(char keyboard[26], const char *guess, int result[WORDLEN]) {
    for (int i = 0; i < WORDLEN; i++) {
        int idx = guess[i] - 'a';
        if (result[i] == 2) keyboard[idx] = 3;        // green
        else if (result[i] == 1 && keyboard[idx] < 2) keyboard[idx] = 2; // yellow
        else if (result[i] == 0 && keyboard[idx] < 1) keyboard[idx] = 1; // gray
    }
}

void print_keyboard(char keyboard[26]) {
    const char *rows[] = {
        "QWERTYUIOP",
        "ASDFGHJKL",
        "ZXCVBNM"
    };

    const char *bg;
    const char *fg = FG_BLACK;

    printf("\n");
    for (int r = 0; r < 3; r++) {
        if (r == 1) printf(" ");   // indent row 2
        if (r == 2) printf("   "); // indent row 3

        for (int i = 0; rows[r][i]; i++) {
            char c = rows[r][i];
            int idx = tolower(c) - 'a';
            switch (keyboard[idx]) {
                case 3: bg = BG_GREEN; fg = FG_BLACK; break;
                case 2: bg = BG_YELLOW; fg = FG_BLACK; break;
                case 1: bg = BG_GRAY; fg = FG_WHITE; break;
                default: bg = BG_WHITE; fg = FG_BLACK; break;
            }
            // print letter with padding and colors
            printf("%s%s %c %s", bg, fg, c, RESET);
            printf("  "); // spacing between keys
        }
        printf("\n\n");
    }
}

int main(void) {
    char allowed[MAXWORDS][WORDLEN+1];
    char solutions[MAXWORDS][WORDLEN+1];
    char keyboard[26];

    int n_allowed = load_words("allowed.txt", allowed, MAXWORDS);
    int n_solutions = load_words("solutions.txt", solutions, MAXWORDS);

    if (n_allowed <= 0 || n_solutions <= 0) {
        fprintf(stderr, "Error: could not load word lists.\n");
        return 1;
    }

    for (int i = 0; i < 26; i++) keyboard[i] = 0; // all white

    srand((unsigned int)time(NULL));
    const char *answer = solutions[rand() % n_solutions];

    char input_buf[256];
    char guess[WORDLEN+1];
    char board[MAXGUESSES][WORDLEN+1] = {{0}};
    int board_res[MAXGUESSES][WORDLEN] = {{0}};
    int row = 0, won = 0;

    while (row < MAXGUESSES && !won) {
        system(CLEAR);

        printf("WORDLE CLONE (5-letter words)\n\n");

        for (int r = 0; r < row; ++r)
            print_colored_row(board[r], board_res[r]);
        for (int r = row; r < MAXGUESSES; ++r)
            print_empty_row();

        print_keyboard(keyboard);

        printf("Guess %d/%d: ", row + 1, MAXGUESSES);
        fflush(stdout);

        if (!fgets(input_buf, sizeof input_buf, stdin)) break;

        size_t L = strlen(input_buf);
        while (L > 0 && (input_buf[L - 1] == '\n' || input_buf[L - 1] == '\r'))
            input_buf[--L] = 0;

        int total_letters = 0;
        int p = 0;
        for (size_t i = 0; i < L; ++i) {
            if (isalpha((unsigned char)input_buf[i])) {
                if (p < WORDLEN)
                    guess[p++] = tolower((unsigned char)input_buf[i]);
                total_letters++;
            }
        }
        guess[p] = 0;

        if (total_letters < WORDLEN) {
            printf("\n⚠️  Too short! Enter a 5-letter word.\n");
            printf("Press Enter to continue...");
            fflush(stdout);
            fgets(input_buf, sizeof input_buf, stdin);
            continue;
        }

        if (!is_valid_word(guess, allowed, n_allowed)) {
            printf("\n⚠️  Word not in list. Try another.\n");
            printf("Press Enter to continue...");
            fflush(stdout);
            fgets(input_buf, sizeof input_buf, stdin);
            continue;
        }

        strcpy(board[row], guess);
        evaluate(guess, answer, board_res[row]);
        update_keyboard(keyboard, guess, board_res[row]);

        int allgreen = 1;
        for (int i = 0; i < WORDLEN; ++i)
            if (board_res[row][i] != 2) { allgreen = 0; break; }

        row++;
        if (allgreen) {
            won = 1;
        }
    }

    system(CLEAR);
    printf("WORDLE CLONE (5-letter words)\n\n");
    for (int r = 0; r < row; ++r)
        print_colored_row(board[r], board_res[r]);
    for (int r = row; r < MAXGUESSES; ++r)
        print_empty_row();
    print_keyboard(keyboard);

    if (won)
        printf("\n🎉 Congratulations! The word was \"%s\".\nYou solved it in %d guesses!\n", answer, row);
    else {
        printf("\n😞 Out of guesses — the word was:\n\n");
        int res_allgreen[WORDLEN] = {2,2,2,2,2};
        print_colored_row(answer, res_allgreen);
    }

    return 0;
}