#include "life.c"

int main(void) {
    int n = 5, m = 5, k = 4;
    bool rows[5][5] = {
        {0, 0, 0, 0, 0},
        {0, 0, 1, 0, 0},
        {0, 0, 1, 0, 0},
        {0, 0, 1, 0, 0},
        {0, 0, 0, 0, 0},
    };
    bool* board[5];
    for (int i = 0; i < n; i++) board[i] = rows[i];

    GameOfLife(board, n, m, k);
    return 0;
}
