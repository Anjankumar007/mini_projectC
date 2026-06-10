/*
 * ============================================================
 *  2D Graphics Editor in C — ncurses version
 *  Features:
 *    - Fullscreen TUI with bordered canvas panel
 *    - Side panel: menu + object list
 *    - Keyboard-driven input (no scanf)
 *    - Shapes: Circle, Rectangle, Line, Triangle
 *    - Status bar with messages
 *    - ncurses colors
 *
 *  Compile:
 *    gcc gfx_editor_ncurses.c -o gfx_editor_ncurses -lncurses -lm
 * ============================================================
 */

#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

/* ── Dimensions ─────────────────────────────────────────── */
#define CANVAS_ROWS  24
#define CANVAS_COLS  70
#define MAX_OBJECTS  50

/* ── Shape IDs ──────────────────────────────────────────── */
#define SHAPE_CIRCLE    1
#define SHAPE_RECTANGLE 2
#define SHAPE_LINE      3
#define SHAPE_TRIANGLE  4

/* ── Color pair IDs ─────────────────────────────────────── */
#define CP_NORMAL   1
#define CP_CANVAS   2
#define CP_MENU     3
#define CP_HILITE   4
#define CP_STATUS   5
#define CP_SHAPE    6
#define CP_TITLE    7
#define CP_DELETED  8

/* ── Data ───────────────────────────────────────────────── */
typedef struct {
    int type, active;
    int x1, y1, x2, y2, r, c3;
} Object;

static char   canvas[CANVAS_ROWS][CANVAS_COLS];
static Object objects[MAX_OBJECTS];
static int    obj_count = 0;

/* ── Windows ────────────────────────────────────────────── */
static WINDOW *win_canvas = NULL;
static WINDOW *win_side   = NULL;
static WINDOW *win_status = NULL;

/* ══════════════════════════════════════════════════════════
 *  CANVAS PIXEL OPS
 * ══════════════════════════════════════════════════════════ */
static void canvas_clear(void) {
    for (int r = 0; r < CANVAS_ROWS; r++)
        for (int c = 0; c < CANVAS_COLS; c++)
            canvas[r][c] = ' ';
}

static void set_pixel(int row, int col, char ch) {
    if (row >= 0 && row < CANVAS_ROWS && col >= 0 && col < CANVAS_COLS)
        canvas[row][col] = ch;
}

/* ══════════════════════════════════════════════════════════
 *  DRAWING ALGORITHMS
 * ══════════════════════════════════════════════════════════ */
static void draw_circle(int cx, int cy, int radius, char ch) {
    int x = 0, y = radius, d = 1 - radius;
    while (x <= y) {
        set_pixel(cy+y,cx+x,ch); set_pixel(cy+y,cx-x,ch);
        set_pixel(cy-y,cx+x,ch); set_pixel(cy-y,cx-x,ch);
        set_pixel(cy+x,cx+y,ch); set_pixel(cy+x,cx-y,ch);
        set_pixel(cy-x,cx+y,ch); set_pixel(cy-x,cx-y,ch);
        if (d < 0) d += 2*x+3;
        else { d += 2*(x-y)+5; y--; }
        x++;
    }
}

static void draw_rectangle(int r1,int c1,int r2,int c2,char ch) {
    if(r1>r2){int t=r1;r1=r2;r2=t;} if(c1>c2){int t=c1;c1=c2;c2=t;}
    for(int c=c1;c<=c2;c++){set_pixel(r1,c,ch);set_pixel(r2,c,ch);}
    for(int r=r1;r<=r2;r++){set_pixel(r,c1,ch);set_pixel(r,c2,ch);}
}

static void draw_line(int r1,int c1,int r2,int c2,char ch) {
    int dr=abs(r2-r1),dc=abs(c2-c1);
    int sr=(r1<r2)?1:-1,sc=(c1<c2)?1:-1,err=dr-dc;
    while(1){
        set_pixel(r1,c1,ch);
        if(r1==r2&&c1==c2) break;
        int e2=2*err;
        if(e2>-dc){err-=dc;r1+=sr;}
        if(e2< dr){err+=dr;c1+=sc;}
    }
}

static void draw_triangle(int r1,int c1,int r2,int c2,int r3,int c3,char ch){
    draw_line(r1,c1,r2,c2,ch);
    draw_line(r2,c2,r3,c3,ch);
    draw_line(r3,c3,r1,c1,ch);
}

/* ══════════════════════════════════════════════════════════
 *  REDRAW CANVAS FROM OBJECTS
 * ══════════════════════════════════════════════════════════ */
static void redraw_canvas(void) {
    canvas_clear();
    for (int i = 0; i < obj_count; i++) {
        if (!objects[i].active) continue;
        Object *o = &objects[i];
        switch (o->type) {
            case SHAPE_CIRCLE:
                draw_circle(o->x1,o->y1,o->r,'*'); break;
            case SHAPE_RECTANGLE:
                draw_rectangle(o->x1,o->y1,o->x2,o->y2,'#'); break;
            case SHAPE_LINE:
                draw_line(o->x1,o->y1,o->x2,o->y2,'-'); break;
            case SHAPE_TRIANGLE:
                draw_triangle(o->x1,o->y1,o->x2,o->y2,o->r,o->c3,'^'); break;
        }
    }
}

/* ══════════════════════════════════════════════════════════
 *  RENDER CANVAS WINDOW
 * ══════════════════════════════════════════════════════════ */
static void render_canvas(void) {
    werase(win_canvas);
    wattron(win_canvas, COLOR_PAIR(CP_CANVAS));
    box(win_canvas, 0, 0);
    /* title bar */
    wattron(win_canvas, COLOR_PAIR(CP_TITLE) | A_BOLD);
    mvwprintw(win_canvas, 0, 2, " CANVAS ");
    wattroff(win_canvas, COLOR_PAIR(CP_TITLE) | A_BOLD);
    wattron(win_canvas, COLOR_PAIR(CP_CANVAS));
    /* pixels */
    wattron(win_canvas, COLOR_PAIR(CP_SHAPE));
    for (int r = 0; r < CANVAS_ROWS; r++)
        for (int c = 0; c < CANVAS_COLS; c++)
            mvwaddch(win_canvas, r+1, c+1, canvas[r][c]);
    wattroff(win_canvas, COLOR_PAIR(CP_SHAPE));
    wattroff(win_canvas, COLOR_PAIR(CP_CANVAS));
    wrefresh(win_canvas);
}

/* ══════════════════════════════════════════════════════════
 *  STATUS BAR
 * ══════════════════════════════════════════════════════════ */
static void status(const char *msg) {
    werase(win_status);
    wattron(win_status, COLOR_PAIR(CP_STATUS) | A_BOLD);
    mvwprintw(win_status, 0, 1, " %s", msg);
    wattroff(win_status, COLOR_PAIR(CP_STATUS) | A_BOLD);
    wrefresh(win_status);
}

/* ══════════════════════════════════════════════════════════
 *  SIDE PANEL — MAIN MENU
 * ══════════════════════════════════════════════════════════ */
static void render_main_menu(int highlight) {
    werase(win_side);
    wattron(win_side, COLOR_PAIR(CP_MENU));
    box(win_side, 0, 0);
    wattron(win_side, COLOR_PAIR(CP_TITLE) | A_BOLD);
    mvwprintw(win_side, 0, 2, " MENU ");
    wattroff(win_side, COLOR_PAIR(CP_TITLE) | A_BOLD);

    const char *items[] = {
        "1. Add Object",
        "2. Delete Object",
        "3. List Objects",
        "4. Clear All",
        "0. Exit"
    };
    int n = 5;
    for (int i = 0; i < n; i++) {
        if (i == highlight)
            wattron(win_side, COLOR_PAIR(CP_HILITE) | A_BOLD);
        else
            wattron(win_side, COLOR_PAIR(CP_MENU));
        mvwprintw(win_side, 2+i*2, 2, "  %-20s", items[i]);
        if (i == highlight) wattroff(win_side, COLOR_PAIR(CP_HILITE) | A_BOLD);
        else                 wattroff(win_side, COLOR_PAIR(CP_MENU));
    }

    /* object count footer */
    wattron(win_side, COLOR_PAIR(CP_STATUS));
    mvwprintw(win_side, CANVAS_ROWS-1, 2, " Objects: %d/%d ", obj_count, MAX_OBJECTS);
    wattroff(win_side, COLOR_PAIR(CP_STATUS));

    wattroff(win_side, COLOR_PAIR(CP_MENU));
    wrefresh(win_side);
}

/* ══════════════════════════════════════════════════════════
 *  SIDE PANEL — OBJECT LIST
 * ══════════════════════════════════════════════════════════ */
static void render_object_list(void) {
    werase(win_side);
    wattron(win_side, COLOR_PAIR(CP_MENU));
    box(win_side, 0, 0);
    wattron(win_side, COLOR_PAIR(CP_TITLE) | A_BOLD);
    mvwprintw(win_side, 0, 2, " OBJECTS ");
    wattroff(win_side, COLOR_PAIR(CP_TITLE) | A_BOLD);

    if (obj_count == 0) {
        wattron(win_side, COLOR_PAIR(CP_MENU));
        mvwprintw(win_side, 2, 2, "  (none yet)");
        wattroff(win_side, COLOR_PAIR(CP_MENU));
        wrefresh(win_side);
        return;
    }

    int row = 2;
    int side_rows, side_cols;
    getmaxyx(win_side, side_rows, side_cols);

    for (int i = 0; i < obj_count && row < side_rows-2; i++) {
        Object *o = &objects[i];
        const char *name;
        char params[40];
        switch (o->type) {
            case SHAPE_CIRCLE:
                name="Circle";
                snprintf(params,sizeof(params),"c=%d,r=%d,R=%d",o->x1,o->y1,o->r);
                break;
            case SHAPE_RECTANGLE:
                name="Rect";
                snprintf(params,sizeof(params),"(%d,%d)-(%d,%d)",o->x1,o->y1,o->x2,o->y2);
                break;
            case SHAPE_LINE:
                name="Line";
                snprintf(params,sizeof(params),"(%d,%d)-(%d,%d)",o->x1,o->y1,o->x2,o->y2);
                break;
            case SHAPE_TRIANGLE:
                name="Tri";
                snprintf(params,sizeof(params),"(%d,%d)(%d,%d)(%d,%d)",
                         o->x1,o->y1,o->x2,o->y2,o->r,o->c3);
                break;
            default: name="?"; params[0]='\0';
        }
        if (o->active)
            wattron(win_side, COLOR_PAIR(CP_SHAPE));
        else
            wattron(win_side, COLOR_PAIR(CP_DELETED));
        mvwprintw(win_side, row, 2, "#%-2d %-5s %s", i+1, name, params);
        if (o->active) wattroff(win_side, COLOR_PAIR(CP_SHAPE));
        else           wattroff(win_side, COLOR_PAIR(CP_DELETED));
        row++;
    }
    wattron(win_side, COLOR_PAIR(CP_MENU));
    wattroff(win_side, COLOR_PAIR(CP_MENU));
    wrefresh(win_side);
}

/* ══════════════════════════════════════════════════════════
 *  INPUT HELPER: read an integer in a mini prompt window
 *  Returns 1 on success, 0 if user pressed ESC/q to cancel
 * ══════════════════════════════════════════════════════════ */
static int prompt_int(const char *label, int *out_val, int lo, int hi) {
    /* draw prompt in status bar */
    werase(win_status);
    wattron(win_status, COLOR_PAIR(CP_STATUS) | A_BOLD);
    mvwprintw(win_status, 0, 1, " %s [%d-%d] (ESC=cancel): ", label, lo, hi);
    wattroff(win_status, COLOR_PAIR(CP_STATUS) | A_BOLD);
    wrefresh(win_status);

    echo();
    curs_set(1);
    char buf[16] = {0};
    int pos = 0;
    int ch;
    int status_y, status_x;
    getyx(win_status, status_y, status_x);

    while (1) {
        ch = wgetch(win_status);
        if (ch == 27) {        /* ESC */
            noecho(); curs_set(0);
            return 0;
        }
        if ((ch == '\n' || ch == KEY_ENTER) && pos > 0) {
            buf[pos] = '\0';
            int v = atoi(buf);
            if (v < lo || v > hi) {
                /* re-prompt with range error */
                werase(win_status);
                wattron(win_status, COLOR_PAIR(CP_STATUS) | A_BOLD);
                mvwprintw(win_status, 0, 1,
                    " %s must be %d-%d. Try again: ", label, lo, hi);
                wattroff(win_status, COLOR_PAIR(CP_STATUS) | A_BOLD);
                wrefresh(win_status);
                pos = 0; memset(buf, 0, sizeof(buf));
                continue;
            }
            *out_val = v;
            noecho(); curs_set(0);
            return 1;
        }
        if ((ch == KEY_BACKSPACE || ch == 127 || ch == '\b') && pos > 0) {
            pos--;
            buf[pos] = '\0';
            /* erase last char on screen */
            int cy, cx; getyx(win_status, cy, cx);
            mvwaddch(win_status, cy, cx-1, ' ');
            wmove(win_status, cy, cx-1);
            wrefresh(win_status);
            continue;
        }
        if (ch == '-' && pos == 0) {
            buf[pos++] = '-';
            waddch(win_status, '-');
            wrefresh(win_status);
        } else if (ch >= '0' && ch <= '9' && pos < 5) {
            buf[pos++] = (char)ch;
            waddch(win_status, ch);
            wrefresh(win_status);
        }
    }
}

/* ══════════════════════════════════════════════════════════
 *  ADD SHAPES
 * ══════════════════════════════════════════════════════════ */
static int add_circle(void) {
    int cx,cy,r;
    if (!prompt_int("Circle - Centre Col", &cx, 0, CANVAS_COLS-1)) return 0;
    render_canvas();
    if (!prompt_int("Circle - Centre Row", &cy, 0, CANVAS_ROWS-1)) return 0;
    render_canvas();
    if (!prompt_int("Circle - Radius",     &r,  1, CANVAS_ROWS/2)) return 0;
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_CIRCLE, 1, cx, cy, 0, 0, r, 0};
    return 1;
}

static int add_rectangle(void) {
    int r1,c1,r2,c2;
    status("Rectangle - Top-Left corner:");
    if (!prompt_int("  Top-Left Row", &r1, 0, CANVAS_ROWS-1)) return 0;
    if (!prompt_int("  Top-Left Col", &c1, 0, CANVAS_COLS-1)) return 0;
    status("Rectangle - Bottom-Right corner:");
    if (!prompt_int("  Bot-Right Row", &r2, 0, CANVAS_ROWS-1)) return 0;
    if (!prompt_int("  Bot-Right Col", &c2, 0, CANVAS_COLS-1)) return 0;
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_RECTANGLE, 1, r1, c1, r2, c2, 0, 0};
    return 1;
}

static int add_line(void) {
    int r1,c1,r2,c2;
    status("Line - Start point:");
    if (!prompt_int("  Start Row", &r1, 0, CANVAS_ROWS-1)) return 0;
    if (!prompt_int("  Start Col", &c1, 0, CANVAS_COLS-1)) return 0;
    status("Line - End point:");
    if (!prompt_int("  End Row",   &r2, 0, CANVAS_ROWS-1)) return 0;
    if (!prompt_int("  End Col",   &c2, 0, CANVAS_COLS-1)) return 0;
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_LINE, 1, r1, c1, r2, c2, 0, 0};
    return 1;
}

static int add_triangle(void) {
    int r1,c1,r2,c2,r3,c3;
    status("Triangle - Vertex 1:");
    if (!prompt_int("  V1 Row",&r1,0,CANVAS_ROWS-1)) return 0;
    if (!prompt_int("  V1 Col",&c1,0,CANVAS_COLS-1)) return 0;
    status("Triangle - Vertex 2:");
    if (!prompt_int("  V2 Row",&r2,0,CANVAS_ROWS-1)) return 0;
    if (!prompt_int("  V2 Col",&c2,0,CANVAS_COLS-1)) return 0;
    status("Triangle - Vertex 3:");
    if (!prompt_int("  V3 Row",&r3,0,CANVAS_ROWS-1)) return 0;
    if (!prompt_int("  V3 Col",&c3,0,CANVAS_COLS-1)) return 0;
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_TRIANGLE, 1, r1, c1, r2, c2, r3, c3};
    return 1;
}

/* ══════════════════════════════════════════════════════════
 *  ADD OBJECT — shape sub-menu
 * ══════════════════════════════════════════════════════════ */
static void menu_add_object(void) {
    if (obj_count >= MAX_OBJECTS) {
        status("Object limit reached! Delete some first.");
        wgetch(win_status);
        return;
    }
    /* Shape selector sub-menu */
    const char *shapes[] = {
        "1. Circle",
        "2. Rectangle",
        "3. Line",
        "4. Triangle",
        "0. Back"
    };
    int n = 5, hi = 0;

    while (1) {
        werase(win_side);
        wattron(win_side, COLOR_PAIR(CP_MENU));
        box(win_side, 0, 0);
        wattron(win_side, COLOR_PAIR(CP_TITLE) | A_BOLD);
        mvwprintw(win_side, 0, 2, " ADD SHAPE ");
        wattroff(win_side, COLOR_PAIR(CP_TITLE) | A_BOLD);
        for (int i = 0; i < n; i++) {
            if (i == hi)
                wattron(win_side, COLOR_PAIR(CP_HILITE) | A_BOLD);
            else
                wattron(win_side, COLOR_PAIR(CP_MENU));
            mvwprintw(win_side, 2+i*2, 2, "  %-20s", shapes[i]);
            if (i == hi) wattroff(win_side, COLOR_PAIR(CP_HILITE)|A_BOLD);
            else         wattroff(win_side, COLOR_PAIR(CP_MENU));
        }
        wattroff(win_side, COLOR_PAIR(CP_MENU));
        wrefresh(win_side);
        status("Arrow keys to navigate, Enter to select, ESC to cancel.");

        int ch = getch();
        if (ch == KEY_UP)   { hi = (hi == 0) ? n-1 : hi-1; continue; }
        if (ch == KEY_DOWN) { hi = (hi+1) % n; continue; }
        if (ch == 27) return;
        if (ch == '\n' || ch == KEY_ENTER) {
            int ok = 0;
            switch (hi) {
                case 0: ok = add_circle();    break;
                case 1: ok = add_rectangle(); break;
                case 2: ok = add_line();      break;
                case 3: ok = add_triangle();  break;
                case 4: return;
            }
            if (ok) {
                redraw_canvas();
                render_canvas();
                render_object_list();
                char msg[64];
                snprintf(msg, sizeof(msg),
                    "Object #%d added! Press any key...", obj_count);
                status(msg);
                wgetch(win_status);
            }
            return;
        }
        /* direct key shortcuts */
        if (ch == '1'||ch=='2'||ch=='3'||ch=='4'||ch=='0') {
            int ok = 0;
            switch (ch) {
                case '1': ok = add_circle();    break;
                case '2': ok = add_rectangle(); break;
                case '3': ok = add_line();      break;
                case '4': ok = add_triangle();  break;
                case '0': return;
            }
            if (ok) {
                redraw_canvas();
                render_canvas();
                render_object_list();
                char msg[64];
                snprintf(msg, sizeof(msg),
                    "Object #%d added! Press any key...", obj_count);
                status(msg);
                wgetch(win_status);
            }
            return;
        }
    }
}

/* ══════════════════════════════════════════════════════════
 *  DELETE OBJECT
 * ══════════════════════════════════════════════════════════ */
static void menu_delete_object(void) {
    if (obj_count == 0) {
        status("No objects to delete. Press any key...");
        wgetch(win_status); return;
    }
    render_object_list();
    int id;
    if (!prompt_int("Object ID to delete (0=cancel)", &id, 0, obj_count)) return;
    if (id == 0) return;
    if (!objects[id-1].active) {
        status("Already deleted. Press any key..."); wgetch(win_status); return;
    }
    objects[id-1].active = 0;
    redraw_canvas();
    render_canvas();
    render_object_list();
    char msg[64];
    snprintf(msg, sizeof(msg), "Object #%d deleted. Press any key...", id);
    status(msg);
    wgetch(win_status);
}

/* ══════════════════════════════════════════════════════════
 *  CLEAR ALL
 * ══════════════════════════════════════════════════════════ */
static void menu_clear_all(void) {
    status("Clear ALL objects? Press Y to confirm, any other key to cancel.");
    int ch = getch();
    if (ch == 'y' || ch == 'Y') {
        for (int i = 0; i < obj_count; i++) objects[i].active = 0;
        obj_count = 0;
        canvas_clear();
        render_canvas();
        render_object_list();
        status("Canvas cleared. Press any key...");
        wgetch(win_status);
    } else {
        status("Cancelled. Press any key...");
        wgetch(win_status);
    }
}

/* ══════════════════════════════════════════════════════════
 *  INIT ncurses
 * ══════════════════════════════════════════════════════════ */
static void init_ncurses(void) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    if (has_colors()) {
        start_color();
        /* background: dark blue, foreground: white */
        init_pair(CP_NORMAL,  COLOR_WHITE,   COLOR_BLACK);
        init_pair(CP_CANVAS,  COLOR_CYAN,    COLOR_BLACK);
        init_pair(CP_MENU,    COLOR_WHITE,   COLOR_BLUE);
        init_pair(CP_HILITE,  COLOR_BLACK,   COLOR_CYAN);
        init_pair(CP_STATUS,  COLOR_BLACK,   COLOR_YELLOW);
        init_pair(CP_SHAPE,   COLOR_GREEN,   COLOR_BLACK);
        init_pair(CP_TITLE,   COLOR_YELLOW,  COLOR_BLUE);
        init_pair(CP_DELETED, COLOR_RED,     COLOR_BLUE);
    }

    bkgd(COLOR_PAIR(CP_NORMAL));
    clear();
    refresh();
}

/* ══════════════════════════════════════════════════════════
 *  CREATE LAYOUT WINDOWS
 *
 *  Terminal layout (requires at least 80x28):
 *
 *  ┌── canvas (CANVAS_COLS+2 wide) ──┐ ┌─ side ─┐
 *  │                                 │ │        │
 *  └─────────────────────────────────┘ └────────┘
 *  [──────────── status bar ──────────────────────]
 * ══════════════════════════════════════════════════════════ */
static void create_windows(void) {
    int scr_rows, scr_cols;
    getmaxyx(stdscr, scr_rows, scr_cols);

    int canvas_win_h = CANVAS_ROWS + 2;   /* +2 for border */
    int canvas_win_w = CANVAS_COLS + 2;
    int side_w       = scr_cols - canvas_win_w - 1;
    if (side_w < 22) side_w = 22;
    int status_h     = 1;

    /* canvas window */
    win_canvas = newwin(canvas_win_h, canvas_win_w, 0, 0);
    /* side panel */
    win_side   = newwin(canvas_win_h, side_w, 0, canvas_win_w + 1);
    /* status bar at bottom */
    win_status = newwin(status_h, scr_cols, canvas_win_h + 1, 0);

    keypad(win_canvas, TRUE);
    keypad(win_side,   TRUE);
    keypad(win_status, TRUE);
}

/* ══════════════════════════════════════════════════════════
 *  MAIN
 * ══════════════════════════════════════════════════════════ */
int main(void) {
    init_ncurses();

    int scr_rows, scr_cols;
    getmaxyx(stdscr, scr_rows, scr_cols);
    if (scr_rows < CANVAS_ROWS+4 || scr_cols < CANVAS_COLS+24) {
        endwin();
        fprintf(stderr,
            "Terminal too small. Need at least %dx%d. Got %dx%d.\n",
            CANVAS_COLS+24, CANVAS_ROWS+4, scr_cols, scr_rows);
        return 1;
    }

    create_windows();
    canvas_clear();
    memset(objects, 0, sizeof(objects));

    /* initial render */
    render_canvas();
    render_main_menu(-1);
    status("Welcome to 2D Graphics Editor! Use number keys or arrow keys + Enter.");

    int hi = 0;
    int running = 1;

    while (running) {
        render_main_menu(hi);

        int ch = getch();

        /* Arrow-key navigation */
        if (ch == KEY_UP)   { hi = (hi == 0) ? 4 : hi-1; continue; }
        if (ch == KEY_DOWN) { hi = (hi+1) % 5; continue; }

        if (ch == '\n' || ch == KEY_ENTER) ch = '1' + hi - (hi == 4 ? 4 : 0);

        switch (ch) {
            case '1': menu_add_object();    break;
            case '2': menu_delete_object(); break;
            case '3':
                render_object_list();
                status("Object list shown. Press any key to return...");
                wgetch(win_status);
                break;
            case '4': menu_clear_all();     break;
            case '0': case 'q': case 'Q':
                running = 0; break;
            default:
                status("Invalid key. Use 1-4 or 0 to exit.");
        }
    }

    /* cleanup */
    delwin(win_canvas);
    delwin(win_side);
    delwin(win_status);
    endwin();
    printf("\nGoodbye from 2D Graphics Editor!\n");
    return 0;
}
