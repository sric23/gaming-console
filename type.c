#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ncurses.h>
#include <ctype.h>
#include <unistd.h>
#include <stdbool.h>


#define SCREEN_WIDTH      80
#define SCREEN_HEIGHT     30     // play area (below UI)
#define MAX_WORDS         10
#define WORD_SPEED        1
#define FALL_INTERVAL_US  350000    // 0.35 s – feel free to lower for harder game
#define DANGER_LINE_Y     (SCREEN_HEIGHT - 1)   // word dies here

static const char *word_list[] = {
    "nebula", "quantum", "velocity", "cipher", "phantom",
    "echo", "glitch", "nova", "drift", "pulse",
    "shadow", "blade", "flux", "void", "zenith",
    "abyss", "helix", "rift", "specter", "chaos",
    "aurora", "vortex", "crypt", "lunar", "ignite",
    "reverb", "haze", "oblivion", "apex", "eternal",
    "wraith", "necrosis", "oblivion", "raven", "grave", 
    "nocturne", "abyss", "eclipse", "venom", "crypt", 
    "gloom", "reaper", "shade", "bleak", "morgue", 
    "cinder", "void", "plague", "spectral", "dread", 
    "maelstrom", "coffin", "lament", "ash", "sinister", 
    "charnel", "nightmare", "despair", "phantom", "decay",
    "penguin", "waffle", "noodle","failure"};

static const int num_words = sizeof(word_list)/sizeof(word_list[0]);

typedef struct {
    char word[32];
    int  x, y;
    bool active;
} FallingWord;

static FallingWord falling_words[MAX_WORDS];
static char input_buffer[64] = {0};
static int  buffer_len = 0;
static int  score = 0;
static int  lives = 5;
static bool game_over = false;

static void init_game(void);
static void init_colors(void);
static void draw_ui(void);
static void draw_danger_line(void);
static void draw_words(void);
static void update_words(void);
static void process_input(void);
static void check_match(void);
static int  rand_word_idx(void);
static int  rand_x_pos(const char *w);

int main(void)
{
    initscr();
    if (!has_colors()) {
        endwin();
        fprintf(stderr, "Your terminal does not support color.\n");
        return EXIT_FAILURE;
    }
    start_color();
    init_colors();
    cbreak();
    noecho();
    nodelay(stdscr, TRUE);   // non-blocking getch()
    keypad(stdscr, TRUE);
    curs_set(0);             // hide cursor

    srand((unsigned)time(NULL));
    init_game();

    /* initial screen */
    draw_ui();
    draw_danger_line();
    refresh();

    /* ---- game loop ---- */
    while (!game_over) {
        process_input();          // <-- instant typing
        update_words();           // move words
        check_match();            // match on ENTER (if any)

        clear();
        draw_ui();
        draw_danger_line();
        draw_words();
        refresh();

        usleep(FALL_INTERVAL_US);
    }

    clear();
    mvprintw(SCREEN_HEIGHT/2, (SCREEN_WIDTH-30)/2,
             "Game Over!  Final Score: %d", score);
    mvprintw(SCREEN_HEIGHT/2 + 2, (SCREEN_WIDTH-40)/2,
             "Press any key to exit...");
    refresh();
    nodelay(stdscr, FALSE);
    getch();
    endwin();
    return EXIT_SUCCESS;
}

static void init_game(void)
{
    memset(falling_words, 0, sizeof(falling_words));
    memset(input_buffer, 0, sizeof(input_buffer));
    buffer_len = 0;
    score = 0;
    lives = 5;
    game_over = false;

    for (int i = 0; i < 3 && i < MAX_WORDS; ++i) {
        int idx = rand_word_idx();
        const char *w = word_list[idx];
        strcpy(falling_words[i].word, w);
        falling_words[i].x = rand_x_pos(w);
        falling_words[i].y = 0;
        falling_words[i].active = true;
    }
}

static void init_colors(void)
{
    init_pair(1, COLOR_CYAN,   COLOR_BLACK);   // falling words
    init_pair(2, COLOR_YELLOW, COLOR_BLACK);   // UI text
    init_pair(3, COLOR_RED,    COLOR_BLACK);   // danger line
}

static void draw_ui(void)
{
    attron(COLOR_PAIR(2));
    mvprintw(0, 0,
        "Typing Game: type the falling word and press ENTER.  ESC = quit");
    attroff(COLOR_PAIR(2));

    mvprintw(1, 0,
        "Lives: %d | Score: %d | Type: %-50s", lives, score, input_buffer);

    /* separator */
    mvprintw(2, 0, "%.*s", SCREEN_WIDTH,
        "──────────────────────────────────────────────────────────────────────────────");
}

static void draw_danger_line(void)
{
    attron(COLOR_PAIR(3) | A_BOLD);
    int y = DANGER_LINE_Y + 3;   // +3 because UI uses lines 0-2
    for (int x = 0; x < SCREEN_WIDTH; ++x)
        mvaddch(y, x, ACS_CKBOARD);   // solid block
    attroff(COLOR_PAIR(3) | A_BOLD);
}

static void draw_words(void)
{
    for (int i = 0; i < MAX_WORDS; ++i) {
        if (!falling_words[i].active) continue;

        int len = strlen(falling_words[i].word);
        int draw_y = falling_words[i].y + 3;   // offset for UI
        int draw_x = falling_words[i].x;

        if (draw_y >= 3 && draw_y < LINES && draw_x >= 0 && draw_x + len < COLS) {
            attron(COLOR_PAIR(1) | A_BOLD);
            mvprintw(draw_y, draw_x, "%s", falling_words[i].word);
            attroff(COLOR_PAIR(1) | A_BOLD);
        }
    }
}

static void process_input(void)
{
    int ch;
    while ((ch = getch()) != ERR) {
        if (ch == 27) {                     // ESC
            game_over = true;
            return;
        }
        if (ch == '\r' || ch == '\n' || ch == KEY_ENTER) {
            check_match();
            buffer_len = 0;
            input_buffer[0] = '\0';
        }
        else if (ch == 127 || ch == KEY_BACKSPACE || ch == KEY_DC) {
            if (buffer_len > 0) {
                --buffer_len;
                input_buffer[buffer_len] = '\0';
            }
        }
        else if (isprint(ch) && buffer_len < (int)sizeof(input_buffer)-1) {
            input_buffer[buffer_len++] = tolower(ch);
            input_buffer[buffer_len] = '\0';
        }

        /* instantly refresh the input line – no waiting for next frame */
        mvprintw(1, 0,
            "Lives: %d | Score: %d | Type: %-50s                    ",
            lives, score, input_buffer);
        refresh();
    }
}

static void update_words(void)
{
    int active = 0;

    for (int i = 0; i < MAX_WORDS; ++i) {
        if (!falling_words[i].active) continue;

        falling_words[i].y += WORD_SPEED;

        if (falling_words[i].y >= DANGER_LINE_Y) {
            falling_words[i].active = false;
            if (--lives <= 0) game_over = true;
        } else {
            ++active;
        }
    }

    /* spawn new word when we have too few */
    if (active < MAX_WORDS / 2) {
        for (int i = 0; i < MAX_WORDS; ++i) {
            if (falling_words[i].active) continue;

            int idx = rand_word_idx();
            const char *w = word_list[idx];
            strcpy(falling_words[i].word, w);
            falling_words[i].x = rand_x_pos(w);
            falling_words[i].y = 0;
            falling_words[i].active = true;
            break;
        }
    }
}

static void check_match(void)
{
    if (buffer_len == 0) return;

    for (int i = 0; i < MAX_WORDS; ++i) {
        if (falling_words[i].active &&
            strcasecmp(falling_words[i].word, input_buffer) == 0) {
            falling_words[i].active = false;
            score += (int)strlen(falling_words[i].word) * 10;
            break;
        }
    }
}


static int rand_word_idx(void) { return rand() % num_words; }

static int rand_x_pos(const char *w)
{
    int len = (int)strlen(w);
    int max_x = SCREEN_WIDTH - len - 2;
    return (max_x > 0) ? (rand() % max_x) : 0;
}