#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <termios.h>

#define USERFILE "users.txt"

void hide_input() {
    struct termios settings;
    tcgetattr(STDIN_FILENO, &settings);
    settings.c_lflag &= ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &settings);
}

void show_input() {
    struct termios settings;
    tcgetattr(STDIN_FILENO, &settings);
    settings.c_lflag |= ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &settings);
}

unsigned long simple_hash(char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    return hash;
}

int user_exists(const char *username) {
    FILE *fp = fopen(USERFILE, "r");
    if (!fp) return 0;

    char file_user[50];
    unsigned long file_hash;

    while (fscanf(fp, "%s %lu", file_user, &file_hash) != EOF) {
        if (strcmp(file_user, username) == 0) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

int login() {
    char username[50], password[50];
    char file_user[50];
    unsigned long file_hash;

    printf("\n===== LOGIN =====\n");
    printf("Username: ");
    scanf("%s", username);

    int attempts = 3;

    while (attempts > 0) {
        printf("Password: ");
        hide_input();
        scanf("%s", password);
        show_input();
        printf("\n");

        unsigned long entered_hash = simple_hash(password);

        FILE *fp = fopen(USERFILE, "r");
        if (!fp) {
            printf("No accounts exist. Please sign up.\n");
            return 0;
        }

        int ok = 0;
        while (fscanf(fp, "%s %lu", file_user, &file_hash) != EOF) {
            if (strcmp(username, file_user) == 0 && file_hash == entered_hash) {
                ok = 1;
                break;
            }
        }
        fclose(fp);

        if (ok) {
            return 1; // login success
        }

        attempts--;
        if (attempts > 0) {
            printf("Incorrect password. Attempts left: %d\n", attempts);
            printf("Try again.\n");
        }
    }

    printf("Too many failed attempts. Login failed.\n");
    return 0;
}

void signup() {
    char username[50], password[50];

    printf("\n===== SIGN UP =====\n");

    printf("Choose a username: ");
    scanf("%s", username);

    if (user_exists(username)) {
        printf("User already exists. Try logging in.\n");
        return;
    }

    printf("Choose a password: ");
    hide_input();
    scanf("%s", password);
    show_input();
    printf("\n");

    unsigned long hashed = simple_hash(password);

    FILE *fp = fopen(USERFILE, "a");
    fprintf(fp, "%s %lu\n", username, hashed);
    fclose(fp);

    printf("Account created successfully!\n");
}

int read_line(char *buf, size_t size) {
    if (!fgets(buf, (int)size, stdin)) return 0;
    size_t len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0';
    return 1;
}

int parse_int(const char *s, int *out) {
    char *end;
    errno = 0;
    long val = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0') return 0;
    *out = (int)val;
    return 1;
}

void restore_terminal() {
    system("stty sane >/dev/null 2>&1");
}

int main(void) {
    int choice;
    printf("===== ACCOUNT SYSTEM =====\n");
    printf("1. Login\n");
    printf("2. Sign Up\n");
    printf("Enter choice: ");
    scanf("%d", &choice);
    getchar(); // flush newline

    int authenticated = 0;

    if (choice == 1) {
        authenticated = login();
        if (authenticated)
            printf("Login successful!\n");
    } else if (choice == 2) {
        signup();
        printf("Please login now.\n");
        authenticated = login();
        if (authenticated)
            printf("Login successful!\n");
    } else {
        printf("Invalid choice.\n");
        return 0;
    }

    if (!authenticated) return 0;

    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    char line[128];

    while (1) {
        printf("\n===== Gaming Console =====\n");
        printf("1. Wordle\n");
        printf("2. Snake\n");
        printf("3. Sudoku\n");
        printf("4. Type Speed\n");
        printf("5. Exit\n");
        printf("Enter a number (1-5): ");
        fflush(stdout);

        if (!read_line(line, sizeof(line))) {
            printf("\nInput closed. Exiting.\n");
            break;
        }

        int game;
        if (!parse_int(line, &game)) {
            printf("Invalid input. Please enter 1-5.\n");
            continue;
        }

        if (game == 5) {
            printf("Gaming Console Exited!!\n");
            break;
        }

        const char *prog = NULL;
        switch (game) {
            case 1: prog = "./wordle"; break;
            case 2: prog = "./snake"; break;
            case 3: prog = "./sudoku"; break;
            case 4: prog = "./type"; break;
            default:
                printf("Invalid choice.\n");
                continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            continue;
        }

        if (pid == 0) {
            char *const argv[] = { (char *)prog, NULL };
            execvp(prog, argv);
            perror("execvp");
            _exit(EXIT_FAILURE);
        } else {
            int status;
            pid_t w = waitpid(pid, &status, 0);
            if (w == -1) perror("waitpid");
            else if (WIFEXITED(status))
                printf("Game exited with code %d\n", WEXITSTATUS(status));
            else if (WIFSIGNALED(status))
                printf("Game terminated by signal %d\n", WTERMSIG(status));

            restore_terminal();
            printf("\nReturning to menu...\n");
        }
    }
    return 0;
}