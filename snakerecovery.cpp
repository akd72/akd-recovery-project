// AKD Recovery Project - Built-in Framebuffer Snake Game
// Designed to hook into minuitwrp (gr_fill, gr_color, gr_flip)

#include <vector>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <linux/input.h>

extern "C" {
    #include "minuitwrp/minui.h"
}

struct Point {
    int x, y;
};

class AKDSnake {
private:
    int gridW, gridH, cellSize;
    int dirX, dirY;
    int score;
    bool gameOver;
    std::vector<Point> snake;
    Point food;

    void spawnFood() {
        food.x = rand() % gridW;
        food.y = rand() % gridH;
    }

public:
    AKDSnake(int screenW, int screenH) {
        srand(time(nullptr));
        cellSize = 36; // Redmi Note 11 Pro (viva) 1080p ekrana uygun blok boyutu
        gridW = screenW / cellSize;
        gridH = screenH / cellSize;
        reset();
    }

    void reset() {
        snake.clear();
        snake.push_back({gridW / 2, gridH / 2});
        dirX = 1;
        dirY = 0;
        score = 0;
        gameOver = false;
        spawnFood();
    }

    // Ses tuşları veya dokunmatik yönlendirme için
    void setDirection(int dx, int dy) {
        if (dx == -dirX && dy == -dirY) return; // Ters yöne dönemez
        dirX = dx;
        dirY = dy;
    }

    void update() {
        if (gameOver) return;

        Point head = {snake[0].x + dirX, snake[0].y + dirY};

        // Duvardan geçme (Wrap-around) - brick stresi varken duvara çarpıp ölmesinler
        if (head.x < 0) head.x = gridW - 1;
        if (head.x >= gridW) head.x = 0;
        if (head.y < 0) head.y = gridH - 1;
        if (head.y >= gridH) head.y = 0;

        // Kendine çarpma kontrolü
        for (const auto& p : snake) {
            if (p.x == head.x && p.y == head.y) {
                gameOver = true;
                return;
            }
        }

        snake.insert(snake.begin(), head);

        if (head.x == food.x && head.y == food.y) {
            score++;
            spawnFood();
        } else {
            snake.pop_back();
        }
    }

    void render() {
        // True-black arka plan (OLED dostu)
        gr_color(0, 0, 0, 255);
        gr_clear();

        // Yılan (Yeşil)
        gr_color(0, 255, 100, 255);
        for (const auto& p : snake) {
            gr_fill(p.x * cellSize, p.y * cellSize,
                    (p.x + 1) * cellSize - 2, (p.y + 1) * cellSize - 2);
        }

        // Yem (Kırmızı)
        gr_color(255, 50, 50, 255);
        gr_fill(food.x * cellSize, food.y * cellSize,
                (food.x + 1) * cellSize - 2, (food.y + 1) * cellSize - 2);

        gr_flip();
    }

    bool isGameOver() const { return gameOver; }
    int getScore() const { return score; }
};

// Recovery GUI butonundan çağrılacak giriş fonksiyonu
extern "C" void akd_launch_snake() {
    AKDSnake game(gr_fb_width(), gr_fb_height());

    while (!game.isGameOver()) {
        // TODO: Recovery input event döngüsünü (ev_get_input) buraya bağla
        game.update();
        game.render();
        usleep(120000); // ~8 FPS akış
    }
}
