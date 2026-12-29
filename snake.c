#include <ncurses.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <unistd.h>

#define MAX_SCORE 256
#define MAX_BERRIES 3
#define FRAME_TIME 170000

typedef struct {
    int x, y;
} vec2;

vec2 snake[MAX_SCORE + 1];
int snake_length=1;
vec2 direction={1, 0};
vec2 berries[MAX_BERRIES];
int num_berries=1;
int score=0;
bool game_running=true;
int screen_width=50;
int screen_height=30;
WINDOW *win;
char score_message[32];
int startx=0;
int starty=0;

bool collide(vec2 a, vec2 b) {
    return a.x == b.x && a.y == b.y;
}

bool collide_snake_body(vec2 point) {
    for (int i=1;i<snake_length;i++) {
        if (collide(point, snake[i])) {
            return true;
        }
    }
    return false;
}

bool is_occupied(vec2 point) {
    if (collide_snake_body(point)||collide(point, snake[0])) {
        return true;
    }
    for (int i=0;i<num_berries;i++) {
        if (collide(point, berries[i])) {
            return true;
        }
    }
    return false;
}

void spawn_berry(int index) {
    vec2 b;
    do {
        b.x=1 + rand() % (screen_width - 2);
        b.y=1 + rand() % (screen_height - 2);
    } while (is_occupied(b)); 
    berries[index]=b;
}

void init_berries() {
    num_berries=MAX_BERRIES;
    for (int i=0;i<num_berries;i++) {
        spawn_berry(i);
    }
}

void draw_border() {
    wattron(win, COLOR_PAIR(3) | A_BOLD);
    for (int x=1;x<screen_width - 1;x++) {
        mvwaddch(win, 0, x, '-');
        mvwaddch(win, screen_height - 1, x, '-');
    }
    for (int y=1;y<screen_height - 1;y++) {
        mvwaddch(win, y, 0, '|');
        mvwaddch(win, y, screen_width - 1, '|');
    }
    mvwaddch(win, 0, 0, '+');
    mvwaddch(win, 0, screen_width - 1, '+');
    mvwaddch(win, screen_height - 1, 0, '+');
    mvwaddch(win, screen_height - 1, screen_width - 1, '+');
    wattroff(win, COLOR_PAIR(3) | A_BOLD);
}

void draw_background() {
    wattron(win, COLOR_PAIR(8));// Background color pair
    for (int y=1;y<screen_height - 1;y++) {
        for (int x=1;x<screen_width - 1;x++) {
            mvwaddch(win, y, x, ' ');// Fill with space to apply background
        }
    }
    wattroff(win, COLOR_PAIR(8));
    
    // Add some cool graphics: random stars or dots for a "space" effect
    wattron(win, COLOR_PAIR(9) | A_BOLD);// White for stars
    int num_stars=20;// Number of stars
    for (int i=0;i<num_stars;i++) {
        int sx=1 + rand() % (screen_width - 2);
        int sy=1 + rand() % (screen_height - 2);
        vec2 star={sx, sy};
        if (!is_occupied(star)) {
            mvwaddch(win, sy, sx, '.');
        }
    }
    wattroff(win, COLOR_PAIR(9) | A_BOLD);
}

void init_game() {
    srand(time(NULL));
    initscr();
    if (!stdscr) {
        fprintf(stderr, "Failed to initialize ncurses\n");
        exit(1);
    }
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    if (screen_width + 20>max_x||screen_height>max_y) { // Add buffer for score/debug
        endwin();
        fprintf(stderr, "Terminal too small for %dx%d game\n", screen_width, screen_height);
        exit(1);
    }
    starty=(max_y - screen_height) / 2;
    startx=(max_x - screen_width) / 2;
    win=newwin(screen_height, screen_width, starty, startx);
    if (!win) {
        endwin();
        fprintf(stderr, "Failed to create game window\n");
        exit(1);
    }
    keypad(stdscr, TRUE);
    noecho();
    nodelay(stdscr, TRUE);
    curs_set(0);
    if (!has_colors()) {
        endwin();
        fprintf(stderr, "Terminal does not support colors\n");
        exit(1);
    }
    start_color();
    // Existing pairs
    init_pair(1, COLOR_RED, COLOR_BLACK);   // Berry
    init_pair(2, COLOR_GREEN, COLOR_BLACK); // Snake head
    init_pair(3, COLOR_YELLOW, COLOR_BLACK);// Border
    // Rainbow for body - cycle through colors
    init_pair(4, COLOR_RED, COLOR_BLACK);
    init_pair(5, COLOR_YELLOW, COLOR_BLACK);
    init_pair(6, COLOR_GREEN, COLOR_BLACK);
    init_pair(7, COLOR_CYAN, COLOR_BLACK);
    init_pair(8, COLOR_BLACK, COLOR_BLUE);  // Background: black text on blue bg
    init_pair(9, COLOR_WHITE, COLOR_BLUE);  // Stars: white on blue bg
    init_pair(10, COLOR_MAGENTA, COLOR_BLACK);// Additional rainbow
    init_pair(11, COLOR_BLUE, COLOR_BLACK);   // Additional rainbow
    
    // Set window background
    wbkgd(win, COLOR_PAIR(8));
    
    snake[0].x=screen_width / 2;
    snake[0].y=screen_height / 2;
    init_berries();
    score=0;
    snprintf(score_message, sizeof(score_message), "Score: %d", score);
}

void play_eat_sound() {
    beep();// Ncurses beep for eating
    usleep(100000);// Short delay to allow sound to play (0.1s)
}

void play_game_over_sound() {
    for (int i=0;i<3;i++) {
        beep();
        usleep(200000);// Longer delay for death sequence
    }
}

void process_input() {
    int ch=getch();
    // Debugging: Show key code
    char debug[32];
    snprintf(debug, sizeof(debug), "Key: %d", ch);
    mvaddstr(starty + screen_height - 1, startx + screen_width + 2, debug);
    
    vec2 new_dir=direction;
    switch (ch) {
        case KEY_LEFT:
            if (direction.x != 1) new_dir=(vec2){-1, 0};
            break;
        case KEY_RIGHT:
            if (direction.x != -1) new_dir=(vec2){1, 0};
            break;
        case KEY_UP:
            if (direction.y != 1) new_dir=(vec2){0, -1};
            break;
        case KEY_DOWN:
            if (direction.y != -1) new_dir=(vec2){0, 1};
            break;
        case ' ':
            if (!game_running) {
                snake_length=1;
                direction=(vec2){1, 0};
                score=0;
                snake[0].x=screen_width / 2;
                snake[0].y=screen_height / 2;
                init_berries();
                snprintf(score_message, sizeof(score_message), "Score: %d", score);
                game_running=true;
            }
            break;
        case 27: // ESC
            game_running=false;
            endwin();
            exit(0);
    }
    direction=new_dir;
}

void update_game() {
    if (!game_running) return;
    for (int i=snake_length - 1;i>0;i--) {
        snake[i]=snake[i - 1];
    }
    snake[0].x += direction.x;
    snake[0].y += direction.y;
    // Debugging: Show snake position
    char debug[32];
    snprintf(debug, sizeof(debug), "Pos: (%d,%d)", snake[0].x, snake[0].y);
    mvaddstr(starty + screen_height - 2, startx + screen_width + 2, debug);
    if (snake[0].x <= 0||snake[0].x >= screen_width - 1 ||
        snake[0].y <= 0||snake[0].y >= screen_height - 1) {
        game_running=false;
        play_game_over_sound();
        return;
    }
    if (collide_snake_body(snake[0])) {
        game_running=false;
        play_game_over_sound();
        return;
    }
    // Check collisions with berries
    for (int i=0;i<num_berries;i++) {
        if (collide(snake[0], berries[i])) {
            if (snake_length<MAX_SCORE) {
                snake_length++;
                score++;
                snprintf(score_message, sizeof(score_message), "Score: %d", score);
                // Replace eaten berry
                spawn_berry(i);
                play_eat_sound();
            } else {
                game_running=false;
                play_game_over_sound();
            }
            break;// Only eat one per frame
        }
    }
}

void draw_game() {
    wclear(win);
    draw_background();// Draw background first
    draw_border();
    // Draw berries
    for (int i=0;i<num_berries;i++) {
        wattron(win, COLOR_PAIR(1) | A_BOLD);
        mvwaddch(win, berries[i].y, berries[i].x, '*');
        wattroff(win, COLOR_PAIR(1) | A_BOLD);
    }
    // Draw snake
    for (int i=0;i<snake_length;i++) {
        int pair;
        if (i == 0) {
            pair=2;// Head green
        } else {
            // Rainbow body: cycle through pairs 4 to 11 (red, yellow, green, cyan, magenta, blue)
            pair=4 + ((i - 1) % 6);// 4 to 9 actually, but adjust if more
        }
        wattron(win, COLOR_PAIR(pair) | A_BOLD);
        mvwaddch(win, snake[i].y, snake[i].x, (i == 0) ? 'O' : '#');
        wattroff(win, COLOR_PAIR(pair) | A_BOLD);
    }
    mvaddstr(starty, startx + screen_width + 2, score_message);
    if (!game_running) {
        mvwaddstr(win, screen_height / 2, screen_width / 2 - 10, "Game Over! Press SPACE to restart or ESC to quit");
    }
    wrefresh(win);
}

int main(int argc, char *argv[]) {
    if (argc == 3 && strcmp(argv[1], "-d") == 0) {
        if (sscanf(argv[2], "%dx%d", &screen_width, &screen_height) != 2 ||
            screen_width<10||screen_height<10) {
            fprintf(stderr, "Usage: %s [-d WxH]\nExample: %s -d 40x25\n", argv[0], argv[0]);
            return 1;
        }
    } else if (argc != 1) {
        fprintf(stderr, "Usage: %s [-d WxH]\nExample: %s -d 40x25\n", argv[0], argv[0]);
        return 1;
    }
    init_game();
    while (true) {
        process_input();
        update_game();
        draw_game();
        struct timespec ts={ .tv_sec=0, .tv_nsec=FRAME_TIME * 1000 };// Microseconds to nanoseconds
        nanosleep(&ts, NULL);
    }
    endwin();
    return 0;
}