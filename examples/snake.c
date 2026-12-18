/*
 * Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
 * SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
 * See LICENSE (with the linking exception) and COPYING in the sdk folder.
 */
/*
 * snake.c - a small Snake game.
 *
 * Steer with a joystick (either port), the arrow keys, or Z Q S D / W A S D. The
 * walls are the edges of the screen. Eat the '@' to grow. After a game over, R
 * plays again; any other key returns to the boot menu.
 *
 * How it works, in short:
 *   - The playing field is rows 2..24, columns 1..40 (row 1 shows the score).
 *   - cells[][] remembers what is on each square: 0 empty, 1 snake, 2 apple.
 *   - The snake's body is a ring buffer of coordinates: new squares are added at
 *     the head, and the oldest square (the tail) is removed unless an apple was
 *     eaten. Only these few squares are redrawn each step, because the Minitel
 *     link carries just 480 characters per second.
 *
 * Tested by tests/snake_test.py, a bot that plays it in the emulator.
 */
#include <stdlib.h>
#include <memo1.h>

MEMO1_PROGRAM("SNAKE")

#define WIDTH   40
#define TOP     2                /* first playing row; row 1 is the score */
#define BOTTOM  24
#define MAXLEN  128              /* a power of two: the ring index is a cheap AND */

/* The body: body_x[head] / body_y[head] is the front, body_x[tail] the end. */
static uint8_t body_x[MAXLEN], body_y[MAXLEN];
/* What is on each square. Indexed [row][column]; row 0 and column 0 are unused so
 * that the screen coordinates (which start at 1) can be used directly. */
static uint8_t cells[BOTTOM + 1][WIDTH + 1];
static uint8_t head, tail;       /* indexes into the ring buffers above */
static uint8_t x, y;             /* where the head is */
static uint8_t dx, dy;           /* direction: 1, 0, or 0xFF which means -1 (see play) */
static uint16_t score;

/* Draw one character at a screen position. */
static void plot(uint8_t px, uint8_t py, char c)
{
    mt_gotoxy(px, py);
    mt_putraw(c);
}

/* Put an apple on a random empty square. */
static void new_apple(void)
{
    uint8_t ax, ay;

    do {
        ax = 1 + rand() % WIDTH;
        ay = TOP + rand() % (BOTTOM - TOP + 1);
    } while (cells[ay][ax]);         /* try again if the square is taken */
    cells[ay][ax] = 2;
    plot(ax, ay, '@');
}

/* Read the controls and change direction. Called once per step. */
static void steer(void)
{
    /* Both joystick ports are read; a set bit means "pressed". */
    uint8_t joy = joy_read(0) | joy_read(1);
    uint8_t key = 0;

    /* Keys typed since the last step: only the last one counts. mt_getkey()
     * understands the Minitel arrow keys (which arrive as 3 bytes). */
    while (mt_kbhit()) key = mt_getkey();
    if (key >= 'A' && key <= 'Z') key += 0x20;     /* lower case */

    /* A snake cannot turn back on itself: UP and DOWN only work when moving
     * sideways (dy == 0), LEFT and RIGHT only when moving up or down (dx == 0). */
    if (((joy & JOY_UP)    || key == 'z' || key == 'w' || key == MT_KEY_UP)    && !dy) { dx = 0; dy = 0xFF; }
    if (((joy & JOY_DOWN)  || key == 's' || key == MT_KEY_DOWN)                && !dy) { dx = 0; dy = 1; }
    if (((joy & JOY_LEFT)  || key == 'q' || key == 'a' || key == MT_KEY_LEFT)  && !dx) { dy = 0; dx = 0xFF; }
    if (((joy & JOY_RIGHT) || key == 'd' || key == MT_KEY_RIGHT)               && !dx) { dy = 0; dx = 1; }
}

/* One game, from the start position until the snake dies. */
static void play(void)
{
    uint8_t found, i;

    /* Empty the board. (found is reused as a loop counter here to save a variable.) */
    for (i = TOP; i <= BOTTOM; ++i) {
        for (found = 1; found <= WIDTH; ++found) cells[i][found] = 0;
    }
    head = tail = 0;
    score = 0;
    x = 20;
    y = 12;
    dx = 1;                          /* start moving right */
    dy = 0;
    body_x[0] = x;
    body_y[0] = y;
    cells[y][x] = 1;

    mt_cls();
    mt_gotoxy(1, 1);
    mt_puts("SCORE: 0");
    plot(x, y, 'O');
    new_apple();

    for (;;) {
        steer();

        /* Move the head. A direction of 0xFF acts as -1 because these are 8 bit
         * numbers that wrap around: 12 + 0xFF = 11 (mod 256). */
        x += dx;
        y += dy;
        if (x < 1 || x > WIDTH || y < TOP || y > BOTTOM) return;   /* hit a wall */
        found = cells[y][x];
        if (found == 1) return;                                    /* hit itself */

        /* Add the new head square to the ring buffer and draw it. */
        head = (head + 1) & (MAXLEN - 1);
        body_x[head] = x;
        body_y[head] = y;
        cells[y][x] = 1;
        plot(x, y, 'O');

        if (found == 2 && score < MAXLEN - 2) {
            /* Ate an apple: the snake grows, so the tail stays where it is. */
            ++score;
            tone_on(NOTE_LA);                  /* a beep, stopped after the delay below */
            mt_gotoxy(8, 1);
            mt_putu(score);
            new_apple();
        } else {
            /* Normal step: erase the tail square. */
            cells[body_y[tail]][body_x[tail]] = 0;
            plot(body_x[tail], body_y[tail], ' ');
            tail = (tail + 1) & (MAXLEN - 1);
        }
        delay_ms(120);                         /* game speed: about 7 steps per second, counting the redraw */
        tone_off();
    }
}

int main(void)
{
    mt_init();
    mt_extended_keyboard(1);     /* the arrow keys send ESC [ A..D (takes 300 ms) */
    mt_cls();
    mt_gotoxy(8, 10);
    mt_puts("SNAKE - press a key");
    mt_getkey();
    srand(mt_entropy);           /* the library counts while it waits for a key, so
                                  * the random numbers depend on how long you waited */

    do {
        play();
        tone_off();
        mt_gotoxy(8, 12);
        mt_puts(" GAME OVER - R to retry ");
        mt_flush();              /* ignore keys pressed during the game */
    } while ((mt_getkey() | 0x20) == 'r');
    return 0;
}
