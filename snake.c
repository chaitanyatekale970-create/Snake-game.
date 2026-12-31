/*
 * Snake Game - C CGI + HTML + CSS (no JavaScript)
 *
 * Build:
 *   gcc snake.c -o snake.cgi
 *
 * Put snake.cgi in your XAMPP cgi-bin folder and make sure the server
 * can execute it. The program stores the game state in snake.dat in the
 * CGI program's working directory.
 *
 * Controls: click/tap the arrow buttons. Each press advances the snake
 * one cell. Since this version deliberately uses no JavaScript, it does
 * not move automatically.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define W 20
#define H 15
#define MAX (W * H)
#define SAVE_FILE "snake.dat"

typedef struct {
    int x[MAX], y[MAX];
    int len, dx, dy, foodx, foody, score, over;
} Game;

static void reset_game(Game *g) {
    memset(g, 0, sizeof(*g));
    g->len = 4;
    g->dx = 1;
    g->dy = 0;
    g->score = 0;
    g->over = 0;
    for (int i = 0; i < g->len; i++) {
        g->x[i] = 8 - i;
        g->y[i] = 7;
    }
}

static int occupied(const Game *g, int x, int y) {
    for (int i = 0; i < g->len; i++)
        if (g->x[i] == x && g->y[i] == y) return 1;
    return 0;
}

static void place_food(Game *g) {
    int tries = 0;
    do {
        g->foodx = rand() % W;
        g->foody = rand() % H;
        tries++;
    } while (occupied(g, g->foodx, g->foody) && tries < 1000);
}

static void save_game(const Game *g) {
    FILE *f = fopen(SAVE_FILE, "wb");
    if (f) {
        fwrite(g, sizeof(*g), 1, f);
        fclose(f);
    }
}

static int load_game(Game *g) {
    FILE *f = fopen(SAVE_FILE, "rb");
    if (!f) return 0;
    int ok = fread(g, sizeof(*g), 1, f) == 1;
    fclose(f);
    if (!ok || g->len < 1 || g->len > MAX ||
        g->foodx < 0 || g->foodx >= W ||
        g->foody < 0 || g->foody >= H) return 0;
    return 1;
}

static void move_snake(Game *g, int ndx, int ndy) {
    if (g->over) return;

    /* Do not allow an immediate 180-degree turn. */
    if (g->len > 1 && ndx == -g->dx && ndy == -g->dy) {
        ndx = g->dx;
        ndy = g->dy;
    }
    g->dx = ndx;
    g->dy = ndy;

    int nx = g->x[0] + g->dx;
    int ny = g->y[0] + g->dy;
    int ate = (nx == g->foodx && ny == g->foody);

    if (nx < 0 || nx >= W || ny < 0 || ny >= H) {
        g->over = 1;
        return;
    }

    /* Moving into the old tail cell is allowed if the tail moves away. */
    int body_end = ate ? g->len : g->len - 1;
    for (int i = 0; i < body_end; i++) {
        if (g->x[i] == nx && g->y[i] == ny) {
            g->over = 1;
            return;
        }
    }

    if (ate && g->len < MAX) g->len++;
    for (int i = g->len - 1; i > 0; i--) {
        g->x[i] = g->x[i - 1];
        g->y[i] = g->y[i - 1];
    }
    g->x[0] = nx;
    g->y[0] = ny;

    if (ate) {
        g->score += 10;
        if (g->len == MAX) g->over = 1;
        else place_food(g);
    }
}

static void render(const Game *g) {
    printf("Content-Type: text/html; charset=UTF-8\r\n\r\n");
    printf("<!doctype html><html lang='en'><head><meta charset='utf-8'>");
    printf("<meta name='viewport' content='width=device-width,initial-scale=1'>");
    printf("<title>Snake Game</title><style>");
    printf("*{box-sizing:border-box}body{margin:0;min-height:100vh;background:#101827;color:#f8fafc;font-family:Arial,sans-serif;display:flex;justify-content:center;align-items:center;padding:18px}");
    printf(".wrap{width:min(100%%,520px);text-align:center}.top{background:#1e293b;padding:18px;border-radius:18px 18px 0 0}");
    printf("h1{margin:0 0 8px;font-size:28px}.score{color:#cbd5e1;font-size:17px}");
    printf(".board{display:grid;grid-template-columns:repeat(%d,1fr);gap:2px;background:#334155;padding:8px;border:2px solid #475569;border-radius:0 0 16px 16px}", W);
    printf(".cell{aspect-ratio:1;background:#172536;border-radius:3px}.snake{background:#22c55e;border-radius:5px}.head{background:#86efac;border:2px solid #15803d}.food{background:#fb7185;border-radius:50%%;box-shadow:0 0 10px #fb7185}");
    printf(".controls{display:grid;grid-template-columns:repeat(3,64px);gap:9px;justify-content:center;margin:20px auto 12px}");
    printf("button{border:0;border-radius:12px;background:#2563eb;color:white;font-size:25px;font-weight:bold;width:64px;height:56px;cursor:pointer;box-shadow:0 4px 0 #1d4ed8}button:active{transform:translateY(3px);box-shadow:0 1px 0 #1d4ed8}.blank{visibility:hidden}.reset{width:auto;height:auto;font-size:16px;padding:12px 20px;background:#e11d48;box-shadow:0 4px 0 #9f1239}.hint{color:#94a3b8;font-size:13px;line-height:1.5}");
    printf("</style></head><body><main class='wrap'><section class='top'><h1>🐍 Snake Game</h1>");
    printf("<div class='score'>Score: %d &nbsp; | &nbsp; Length: %d</div></section>", g->score, g->len);
    printf("<div class='board'>");
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            const char *cl = "cell";
            if (x == g->foodx && y == g->foody) cl = "cell food";
            for (int i = 0; i < g->len; i++) {
                if (g->x[i] == x && g->y[i] == y) {
                    cl = (i == 0) ? "cell snake head" : "cell snake";
                    break;
                }
            }
            printf("<div class='%s'></div>", cl);
        }
    }
    printf("</div>");
    if (g->over)
        printf("<h2 style='color:#fda4af'>Game Over!</h2><p>Final score: %d</p>", g->score);
    else
        printf("<p class='hint'>Arrow button dabao. Har tap par snake ek step chalega.</p>");
    printf("<form method='get' action=''>");
    printf("<div class='controls'>");
    printf("<span class='blank'></span><button name='dir' value='U' aria-label='Up'>↑</button><span class='blank'></span>");
    printf("<button name='dir' value='L' aria-label='Left'>←</button><button name='dir' value='D' aria-label='Down'>↓</button><button name='dir' value='R' aria-label='Right'>→</button>");
    printf("</div><button class='reset' name='new' value='1'>New Game</button></form>");
    printf("<p class='hint'>C language + CGI + HTML/CSS · No JavaScript</p></main></body></html>");
}

int main(void) {
    Game game;
    srand((unsigned int)time(NULL));

    const char *qs = getenv("QUERY_STRING");
    if (qs && strstr(qs, "new=1")) {
        reset_game(&game);
        place_food(&game);
    } else {
        if (!load_game(&game)) {
            reset_game(&game);
            place_food(&game);
        }
        if (qs && strstr(qs, "dir=")) {
            if (strstr(qs, "dir=U")) move_snake(&game, 0, -1);
            else if (strstr(qs, "dir=D")) move_snake(&game, 0, 1);
            else if (strstr(qs, "dir=L")) move_snake(&game, -1, 0);
            else if (strstr(qs, "dir=R")) move_snake(&game, 1, 0);
        }
    }

    save_game(&game);
    render(&game);
    return 0;
}
