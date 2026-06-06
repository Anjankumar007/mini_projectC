/*
 * ============================================================
 *  2D Graphics Editor in C  — VS Code / Windows compatible
 *  Fix: fflush(stdout) after every printf prompt
 *       + robust read_int that never infinite-loops
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define ROWS        30
#define COLS        80
#define MAX_OBJECTS 50

#define SHAPE_CIRCLE    1
#define SHAPE_RECTANGLE 2
#define SHAPE_LINE      3
#define SHAPE_TRIANGLE  4

char canvas[ROWS][COLS];

typedef struct {
    int type, active;
    int x1, y1, x2, y2, r, c3;
} Object;

Object objects[MAX_OBJECTS];
int    obj_count = 0;

/* ══════════════════════════════════════════════════════════
 *  THE FIX: robust input reader
 *  - fflush(stdout) so prompt appears BEFORE waiting
 *  - clears entire line on bad input, never spins
 * ══════════════════════════════════════════════════════════ */
int read_int(const char *prompt) {
    int val;
    while (1) {
        printf("%s", prompt);
        fflush(stdout);                   /* <-- CRITICAL for VS Code/Windows */
        if (scanf(" %d", &val) == 1) {   /* leading space skips whitespace   */
            /* drain rest of line */
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF);
            return val;
        }
        /* bad input: drain entire line and retry */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
        printf("  [!] Enter a valid number.\n");
        fflush(stdout);
    }
}

/* ══════════════════════════════════════════════════════════
 *  CANVAS
 * ══════════════════════════════════════════════════════════ */
void clear_canvas(void) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            canvas[r][c] = ' ';
}

void set_pixel(int row, int col, char ch) {
    if (row >= 0 && row < ROWS && col >= 0 && col < COLS)
        canvas[row][col] = ch;
}

void display_canvas(void) {
    printf("\n+");
    for (int c = 0; c < COLS; c++) printf("-");
    printf("+\n");
    for (int r = 0; r < ROWS; r++) {
        printf("|");
        for (int c = 0; c < COLS; c++) printf("%c", canvas[r][c]);
        printf("|\n");
    }
    printf("+");
    for (int c = 0; c < COLS; c++) printf("-");
    printf("+\n");
    fflush(stdout);
}

/* ══════════════════════════════════════════════════════════
 *  DRAWING
 * ══════════════════════════════════════════════════════════ */
void draw_circle(int cx, int cy, int radius, char ch) {
    int x = 0, y = radius, d = 1 - radius;
    while (x <= y) {
        set_pixel(cy+y, cx+x, ch); set_pixel(cy+y, cx-x, ch);
        set_pixel(cy-y, cx+x, ch); set_pixel(cy-y, cx-x, ch);
        set_pixel(cy+x, cx+y, ch); set_pixel(cy+x, cx-y, ch);
        set_pixel(cy-x, cx+y, ch); set_pixel(cy-x, cx-y, ch);
        if (d < 0) d += 2*x + 3;
        else     { d += 2*(x-y) + 5; y--; }
        x++;
    }
}

void draw_rectangle(int r1, int c1, int r2, int c2, char ch) {
    if (r1>r2){int t=r1;r1=r2;r2=t;} if (c1>c2){int t=c1;c1=c2;c2=t;}
    for (int c=c1;c<=c2;c++){set_pixel(r1,c,ch);set_pixel(r2,c,ch);}
    for (int r=r1;r<=r2;r++){set_pixel(r,c1,ch);set_pixel(r,c2,ch);}
}

void draw_line(int r1, int c1, int r2, int c2, char ch) {
    int dr=abs(r2-r1), dc=abs(c2-c1);
    int sr=(r1<r2)?1:-1, sc=(c1<c2)?1:-1, err=dr-dc;
    while(1){
        set_pixel(r1,c1,ch);
        if(r1==r2&&c1==c2) break;
        int e2=2*err;
        if(e2>-dc){err-=dc;r1+=sr;}
        if(e2< dr){err+=dr;c1+=sc;}
    }
}

void draw_triangle(int r1,int c1,int r2,int c2,int r3,int c3,char ch){
    draw_line(r1,c1,r2,c2,ch);
    draw_line(r2,c2,r3,c3,ch);
    draw_line(r3,c3,r1,c1,ch);
}

/* ══════════════════════════════════════════════════════════
 *  REDRAW ALL
 * ══════════════════════════════════════════════════════════ */
void redraw_canvas(void) {
    clear_canvas();
    for (int i = 0; i < obj_count; i++) {
        if (!objects[i].active) continue;
        Object *o = &objects[i];
        switch (o->type) {
            case SHAPE_CIRCLE:
                draw_circle(o->x1,o->y1,o->r,'*'); break;
            case SHAPE_RECTANGLE:
                draw_rectangle(o->x1,o->y1,o->x2,o->y2,'*'); break;
            case SHAPE_LINE:
                draw_line(o->x1,o->y1,o->x2,o->y2,'_'); break;
            case SHAPE_TRIANGLE:
                draw_triangle(o->x1,o->y1,o->x2,o->y2,o->r,o->c3,'*'); break;
        }
    }
}

/* ══════════════════════════════════════════════════════════
 *  ADD SHAPES
 * ══════════════════════════════════════════════════════════ */
void add_circle(void) {
    int cx = read_int("  Centre column (0-79): ");
    int cy = read_int("  Centre row    (0-29): ");
    int r  = read_int("  Radius        (1-14): ");
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_CIRCLE, 1, cx, cy, 0, 0, r, 0};
    printf("  [+] Circle added as Object #%d.\n", obj_count);
    fflush(stdout);
}

void add_rectangle(void) {
    printf("  Enter top-left corner:\n"); fflush(stdout);
    int r1 = read_int("    Row: ");
    int c1 = read_int("    Col: ");
    printf("  Enter bottom-right corner:\n"); fflush(stdout);
    int r2 = read_int("    Row: ");
    int c2 = read_int("    Col: ");
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_RECTANGLE, 1, r1, c1, r2, c2, 0, 0};
    printf("  [+] Rectangle added as Object #%d.\n", obj_count);
    fflush(stdout);
}

void add_line(void) {
    printf("  Enter start point:\n"); fflush(stdout);
    int r1 = read_int("    Row: ");
    int c1 = read_int("    Col: ");
    printf("  Enter end point:\n"); fflush(stdout);
    int r2 = read_int("    Row: ");
    int c2 = read_int("    Col: ");
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_LINE, 1, r1, c1, r2, c2, 0, 0};
    printf("  [+] Line added as Object #%d.\n", obj_count);
    fflush(stdout);
}

void add_triangle(void) {
    printf("  Enter Vertex 1:\n"); fflush(stdout);
    int r1 = read_int("    Row: "); int c1 = read_int("    Col: ");
    printf("  Enter Vertex 2:\n"); fflush(stdout);
    int r2 = read_int("    Row: "); int c2 = read_int("    Col: ");
    printf("  Enter Vertex 3:\n"); fflush(stdout);
    int r3 = read_int("    Row: "); int c3 = read_int("    Col: ");
    Object *o = &objects[obj_count++];
    *o = (Object){SHAPE_TRIANGLE, 1, r1, c1, r2, c2, r3, c3};
    printf("  [+] Triangle added as Object #%d.\n", obj_count);
    fflush(stdout);
}

/* ══════════════════════════════════════════════════════════
 *  LIST & DELETE
 * ══════════════════════════════════════════════════════════ */
void list_objects(void) {
    if (obj_count == 0) { printf("  No objects yet.\n"); fflush(stdout); return; }
    printf("\n  %-4s %-12s %-8s Parameters\n","ID","Type","Status");
    printf("  %-4s %-12s %-8s ----------\n","----","------------","--------");
    for (int i = 0; i < obj_count; i++) {
        Object *o = &objects[i];
        const char *name, *status = o->active ? "Active" : "Deleted";
        char params[120];
        switch (o->type) {
            case SHAPE_CIRCLE:
                name="Circle";
                sprintf(params,"centre col=%d row=%d  radius=%d",o->x1,o->y1,o->r);
                break;
            case SHAPE_RECTANGLE:
                name="Rectangle";
                sprintf(params,"(%d,%d)->(%d,%d)",o->x1,o->y1,o->x2,o->y2);
                break;
            case SHAPE_LINE:
                name="Line";
                sprintf(params,"(%d,%d)->(%d,%d)",o->x1,o->y1,o->x2,o->y2);
                break;
            case SHAPE_TRIANGLE:
                name="Triangle";
                sprintf(params,"(%d,%d),(%d,%d),(%d,%d)",
                        o->x1,o->y1,o->x2,o->y2,o->r,o->c3);
                break;
            default: name="?"; params[0]='\0';
        }
        printf("  %-4d %-12s %-8s %s\n",i+1,name,status,params);
    }
    printf("\n");
    fflush(stdout);
}

void delete_object(void) {
    list_objects();
    if (obj_count == 0) return;
    int id = read_int("  Object ID to delete (0 to cancel): ");
    if (id == 0) return;
    if (id < 1 || id > obj_count) { printf("  Invalid ID.\n"); fflush(stdout); return; }
    if (!objects[id-1].active)    { printf("  Already deleted.\n"); fflush(stdout); return; }
    objects[id-1].active = 0;
    redraw_canvas();
    printf("  [-] Object #%d deleted.\n", id);
    fflush(stdout);
}

/* ══════════════════════════════════════════════════════════
 *  MENUS
 * ══════════════════════════════════════════════════════════ */
void print_main_menu(void) {
    printf("\n");
    printf("+----------------------------------+\n");
    printf("|    2D Graphics Editor (C)        |\n");
    printf("+----------------------------------+\n");
    printf("|  1. Add Object                   |\n");
    printf("|  2. Delete Object                |\n");
    printf("|  3. Display Canvas               |\n");
    printf("|  4. List Objects                 |\n");
    printf("|  5. Clear All                    |\n");
    printf("|  0. Exit                         |\n");
    printf("+----------------------------------+\n");
    fflush(stdout);
}

void print_add_menu(void) {
    printf("\n");
    printf("  +------------------------------+\n");
    printf("  |  Select Shape                |\n");
    printf("  +------------------------------+\n");
    printf("  |  1. Circle                   |\n");
    printf("  |  2. Rectangle                |\n");
    printf("  |  3. Line                     |\n");
    printf("  |  4. Triangle                 |\n");
    printf("  |  0. Back                     |\n");
    printf("  +------------------------------+\n");
    fflush(stdout);
}

/* ══════════════════════════════════════════════════════════
 *  MAIN
 * ══════════════════════════════════════════════════════════ */
int main(void) {
    clear_canvas();
    memset(objects, 0, sizeof(objects));

    printf("  ================================\n");
    printf("  2D Character Graphics Editor\n");
    printf("  Canvas: %d rows x %d cols\n", ROWS, COLS);
    printf("  ================================\n");
    fflush(stdout);

    int running = 1;
    while (running) {
        print_main_menu();
        int choice = read_int("  Choice: ");

        switch (choice) {

            case 1: {
                if (obj_count >= MAX_OBJECTS) {
                    printf("  Object limit reached!\n"); fflush(stdout); break;
                }
                print_add_menu();
                int sub = read_int("  Choice: ");
                switch (sub) {
                    case 1: add_circle();    break;
                    case 2: add_rectangle(); break;
                    case 3: add_line();      break;
                    case 4: add_triangle();  break;
                    case 0: break;
                    default: printf("  Invalid shape.\n"); fflush(stdout);
                }
                redraw_canvas();
                break;
            }

            case 2: delete_object();  break;

            case 3:
                redraw_canvas();
                display_canvas();
                break;

            case 4: list_objects(); break;

            case 5:
                for (int i = 0; i < obj_count; i++) objects[i].active = 0;
                obj_count = 0;
                clear_canvas();
                printf("  Canvas cleared.\n"); fflush(stdout);
                break;

            case 0:
                running = 0;
                printf("\n  Goodbye!\n\n"); fflush(stdout);
                break;

            default:
                printf("  Invalid option. Enter 0-5.\n"); fflush(stdout);
        }
    }
    return 0;
}
