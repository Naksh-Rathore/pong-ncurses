#include <ncurses.h>
#include <stdbool.h>

// Fits my terminal fully length-wise and leave a character width-wise for the score
#define BOARD_LENGTH 211 
#define BOARD_WIDTH 48 

#define PADDLE_LENGTH 10
#define PADDLES_SIZE 2 
#define PADDLE_BOT_FREEZE_FRAMES 1 // Amount of frames that the bot is frozen, to make it vary in difficulty

#define RESET_WAIT_TIME_MS 3000
#define TIME_BETWEEN_FRAMES_MS 41 // 41ms is the amount of time between frames on 24FPS

struct board {
    int length;
    int width;

    char visual_char;
};

void board_draw(struct board *board);

// y, x instead of x, y to align with ncurses
struct vec2 {
    int y;
    int x;
};

struct vec2 add_vec2(struct vec2 a, struct vec2 b);

struct paddle {
    struct vec2 position;
    int length;
    
    int key_up;
    int key_down;

    bool is_ai;
    int ai_frames;

    int score;
    char visual_char;
};

// Forward declare for the paddle_move functions
struct ball;

void paddle_draw(struct paddle *paddle, struct board *board);
void paddle_move(struct paddle *paddle, struct board *board, struct ball *ball, int key);
void paddle_move_ai(struct paddle *paddle, struct board *board, struct ball *ball);

struct ball {
    struct vec2 position;
    struct vec2 velocity;

    char visual_char;
};

void ball_draw(struct ball *ball);
void ball_move(struct ball *ball, struct paddle **paddles, int paddles_size, struct board *board);

void draw(struct board *board, struct ball *ball, struct paddle **paddles, int paddles_size);
void move_objects(struct paddle **paddles, int paddles_size, struct ball *ball, struct board *board, int key);

void increase_score(struct paddle *paddle_scored, struct ball *ball, struct board *board);

int main(int argc, char **argv)
{

    struct board board = { BOARD_LENGTH, BOARD_WIDTH, '#' };

    struct paddle paddle_right = { .position = {3, 3}, PADDLE_LENGTH, KEY_UP, KEY_DOWN, false, 0, 0, ')' }; 
    struct paddle paddle_left = { .position = {3, board.length - 3}, PADDLE_LENGTH, 0, 0, true, 0, 0, '(' }; // Keys are 0 since it is an AI paddle

    struct paddle *paddles[PADDLES_SIZE] = { &paddle_right, &paddle_left };

    struct ball ball = { .position = {board.width / 2, board.length / 2}, .velocity = {1, -1}, 'O' };

    bool is_playing = true;

    initscr();

    keypad(stdscr, TRUE);
    noecho();
    timeout(TIME_BETWEEN_FRAMES_MS);

    while (is_playing) {

        int key = getch();

        if (key == KEY_BACKSPACE)
            is_playing = false;

        erase();
        
        draw(&board, &ball, paddles, PADDLES_SIZE);
        move_objects(paddles, PADDLES_SIZE, &ball, &board, key);

        refresh();
    }

    endwin();
    return 0;
}

void board_draw(struct board *board)
{
    move(0, 0);

    for (int x = 0; x <= board->length; x++) 
        addch(board->visual_char);

    // Bottom border 
    move(board->width, 0);
    for (int x = 0; x <= board->length; x++) 
        addch(board->visual_char);

    // Left border 
    for (int y = 1; y < board->width; y++)
        mvaddch(y, 0, board->visual_char);

    // Right border 
    for (int y = 1; y < board->width; y++) 
        mvaddch(y, board->length, board->visual_char);

    move(0, 0);
}

struct vec2 add_vec2(struct vec2 a, struct vec2 b) 
{
    struct vec2 c = { a.y + b.y, a.x + b.x };
    return c;
}

void paddle_draw(struct paddle *paddle, struct board *board)
{
    for (int y = 0; y < paddle->length; y++)
        mvaddch(y + paddle->position.y, paddle->position.x, paddle->visual_char);

    // Draw score
    mvprintw(board->width + 1, paddle->position.x, "%d", paddle->score);

    move(0, 0);
}

void paddle_move(struct paddle *paddle, struct board *board, struct ball *ball, int key) 
{
    if (paddle->is_ai) {
        paddle_move_ai(paddle, board, ball);
        return;
    }

    if (key == paddle->key_up && paddle->position.y > 1)
        paddle->position.y -= 1;
    else if (key == paddle->key_down && paddle->position.y < (board->width - paddle->length))
        paddle->position.y += 1;
}

void paddle_move_ai(struct paddle *paddle, struct board *board, struct ball *ball)
{
    if (!paddle->is_ai)
        return;

    paddle->ai_frames++;

    // Make the bot beatable by only moving every nth frame
    if (paddle->ai_frames % PADDLE_BOT_FREEZE_FRAMES != 0)
        return;

    int paddle_center = paddle->position.y + paddle->length / 2;

    if (ball->position.y > paddle_center && paddle->position.y < board->width - paddle->length) 
        paddle->position.y++;

    else if (ball->position.y < paddle_center && paddle->position.y > 1)
        paddle->position.y--;
}

void ball_draw(struct ball *ball) 
{
    move(ball->position.y, ball->position.x);
    addch(ball->visual_char);

    move(0, 0);
}

void ball_move(struct ball *ball, struct paddle **paddles, int paddles_size, struct board *board)
{
    struct vec2 next = add_vec2(ball->position, ball->velocity);

    if (next.y <= 1) {
        next.y = 1;
        ball->velocity.y *= -1;
    }

    if (next.y >= board->width - 1) {
        next.y = board->width - 1;
        ball->velocity.y *= -1;
    }

    for (int i = 0; i < paddles_size; i++) {
        struct paddle *paddle = paddles[i];
        if (next.x == paddle->position.x) {
            if (next.y >= paddle->position.y && next.y < paddle->position.y + paddle->length) {
                ball->velocity.x *= -1;
                next.x = ball->position.x; // Bounce back visually out of paddle frame
                break;
            }
        }
    }

    // No collision with left/right walls
    ball->position = next;

    if (ball->position.x < paddles[0]->position.x)
        increase_score(paddles[1], ball, board);
    else if (ball->position.x > paddles[1]->position.x)
        increase_score(paddles[0], ball, board);
}

void draw(struct board *board, struct ball *ball, struct paddle **paddles, int paddles_size)
{
    board_draw(board);

    for (int i = 0; i < paddles_size; i++)
        paddle_draw(paddles[i], board);

    ball_draw(ball);
}

void increase_score(struct paddle *paddle_scored, struct ball *ball, struct board *board) 
{
    paddle_scored->score += 1;
    paddle_draw(paddle_scored, board);

    ball->position.x = board->length / 2;
    ball->position.y = board->width / 2;

    // Invert horizontal velocity on spawn reset so loser serves
    ball->velocity.x *= -1;

    refresh();
    napms(RESET_WAIT_TIME_MS);
}

void move_objects(struct paddle **paddles, int paddles_size, struct ball *ball, struct board *board, int key) 
{
    for (int i = 0; i < paddles_size; i++)
        paddle_move(paddles[i], board, ball, key);

    ball_move(ball, paddles, paddles_size, board);
}
