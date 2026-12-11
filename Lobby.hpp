#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "Utils.hpp"
#include "Poolball.hpp"
#include "PlayerInput.hpp"

using namespace std;

enum LobbyAction
{
    LOBBY_NONE,
    LOBBY_START,
    LOBBY_EXIT
};

enum LobbyPage
{
    PAGE_MAIN,
    PAGE_HELP
};

struct MenuButton
{
    sf::FloatRect rect;
    string label;
    bool hover;
};

class Lobby
{
private:
    sf::Font* font;
    LobbyPage page;
    vector<MenuButton> buttons;
    vector<PoolBall> decor;    
    float clockTime;

    void addButton(const string& label, float y)
    {
        MenuButton b;
        b.rect = sf::FloatRect(WINDOW_W / 2.0f - 170, y, 340, 58);
        b.label = label;
        b.hover = false;
        buttons.push_back(b);
    }

    void setPage(LobbyPage p)
    {
        page = p;
        buttons.clear();

        if (page == PAGE_MAIN)
        {
            addButton("MULAI MAIN", 370);
            addButton("CARA BERMAIN", 445);
            addButton("KELUAR", 520);
        }
        else
        {
            addButton("KEMBALI", 548);
        }
    }

    void updateDecor(float dt)
    {
        sf::FloatRect area(0, 0, WINDOW_W, WINDOW_H);

        for (int i = 0; i < decor.size(); i++)
        {
            decor[i].update(dt);
            decor[i].bounceInside(area);

            if (vecLength(decor[i].getVelocity()) < 70.0f)
            {
                float ang = randomFloat(0, 2 * PI);
                float spd = randomFloat(150, 260);
                decor[i].setVelocity(sf::Vector2f(cos(ang) * spd, sin(ang) * spd));
            }
        }

        handleBallCollisions(decor);
    }

    void drawButton(sf::RenderWindow& window, MenuButton& b)
    {
        sf::RectangleShape box(sf::Vector2f(b.rect.width, b.rect.height));
        box.setPosition(b.rect.left, b.rect.top);

        sf::RectangleShape shadow = box;
        shadow.move(0, 5);
        shadow.setFillColor(sf::Color(0, 0, 0, 100));
        window.draw(shadow);

        if (b.hover)
        {
            box.setFillColor(sf::Color(36, 150, 92, 245));
            box.setOutlineColor(sf::Color(255, 215, 90));
        }
        else
        {
            box.setFillColor(sf::Color(16, 72, 46, 225));
            box.setOutlineColor(sf::Color(120, 175, 140));
        }

        box.setOutlineThickness(2);
        window.draw(box);

        drawText(window, font, b.label, 26,
                 b.rect.left + b.rect.width / 2.0f,
                 b.rect.top + b.rect.height / 2.0f,
                 sf::Color::White, true, true);
    }

    void drawMain(sf::RenderWindow& window)
    {
        float cx = WINDOW_W / 2.0f;
        float bob = sin(clockTime * 2.0f) * 4.0f;     // judul naik-turun pelan

        drawText(window, font, "BILLIARD", 92, cx + 4, 144 + bob + 5,
                 sf::Color(0, 0, 0, 150), true, true);
        drawText(window, font, "BILLIARD", 92, cx, 144 + bob,
                 sf::Color(250, 205, 60), true, true);

        drawText(window, font, "Simulasi Permainan Billiard 2D", 24, cx, 222,
                 sf::Color(225, 235, 228), true);

        sf::RectangleShape line(sf::Vector2f(300, 2));
        line.setOrigin(150, 1);
        line.setPosition(cx, 262);
        line.setFillColor(sf::Color(250, 205, 60, 160));
        window.draw(line);

        for (int i = 0; i < buttons.size(); i++)
        {
            drawButton(window, buttons[i]);
        }

        drawText(window, font, "Kelompok 10  -  Ilmu Komputer UNJ  -  C++ & SFML 2.4.2",
                 15, cx, 725, sf::Color(255, 255, 255, 150), true);
    }

    void drawHelp(sf::RenderWindow& window)
    {
        float cx = WINDOW_W / 2.0f;

        sf::RectangleShape panel(sf::Vector2f(720, 560));
        panel.setPosition(cx - 360, 70);
        panel.setFillColor(sf::Color(0, 0, 0, 175));
        panel.setOutlineThickness(2);
        panel.setOutlineColor(sf::Color(250, 205, 60, 200));
        window.draw(panel);

        drawText(window, font, "CARA BERMAIN", 44, cx, 125,
                 sf::Color(250, 205, 60), true, true);

        const char* lines[] =
        {
            "1.  Gerakkan mouse untuk membidik arah pukulan.",
            "2.  TAHAN klik kiri untuk mengisi kekuatan pukulan.",
            "3.  LEPAS klik kiri untuk memukul bola putih.",
            "4.  Klik kanan saat mengisi kekuatan untuk membatalkan.",
            "5.  Garis putus-putus menunjukkan lintasan dan titik",
            "     tumbukan pertama bola putih (ghost ball).",
            "6.  Tekan R untuk menyusun ulang bola.",
            "7.  Tekan Tab untuk menampilkan/menyembunyikan panel analisis.",
            "8.  Tekan Esc saat bermain untuk kembali ke lobby."
        };

        int n = sizeof(lines) / sizeof(lines[0]);

        for (int i = 0; i < n; i++)
        {
            drawText(window, font, lines[i], 20, cx - 320, 180 + i * 42.0f,
                     sf::Color(240, 245, 242), false);
        }

        for (int i = 0; i < buttons.size(); i++)
        {
            drawButton(window, buttons[i]);
        }
    }

public:
    Lobby()
    {
        font = NULL;
        page = PAGE_MAIN;
        clockTime = 0;
    }

    void initialize(sf::Font* f)
    {
        font = f;
        decor = createBalls(18, font);

        for (int i = 0; i < decor.size(); i++)
        {
            int col = i % 5;
            int row = i / 5;

            sf::Vector2f pos(110 + col * 220 + randomFloat(-40, 40),
                              90 + row * 280 + randomFloat(-40, 40));
            decor[i].setPosition(pos);

            float ang = randomFloat(0, 2 * PI);
            float spd = randomFloat(150, 260);
            decor[i].setVelocity(sf::Vector2f(cos(ang) * spd, sin(ang) * spd));
        }

        setPage(PAGE_MAIN);
    }

    void reset()
    {
        setPage(PAGE_MAIN);
    }

    LobbyAction update(float dt, PlayerInput& input)
    {
        clockTime += dt;
        updateDecor(dt);

        sf::Vector2f m = input.getMousePosition();

        for (int i = 0; i < buttons.size(); i++)
        {
            buttons[i].hover = buttons[i].rect.contains(m);
        }

        int chosen = -1;

        if (input.wasLeftPressed())
        {
            for (int i = 0; i < buttons.size(); i++)
            {
                if (buttons[i].hover) chosen = i;
            }
        }

        if (page == PAGE_MAIN)
        {
            if (input.wasEnterPressed()) return LOBBY_START;

            if (chosen == 0) return LOBBY_START;
            if (chosen == 1) setPage(PAGE_HELP);
            if (chosen == 2) return LOBBY_EXIT;
        }
        else
        {
            if (chosen == 0 || input.wasBackPressed() || input.wasEnterPressed())
            {
                setPage(PAGE_MAIN);
            }
        }

        return LOBBY_NONE;
    }

    void draw(sf::RenderWindow& window)
    {
        window.draw(makeGradient(0, 0, WINDOW_W, WINDOW_H,
                                 sf::Color(10, 40, 32), sf::Color(6, 18, 22)));

        for (int i = 0; i < decor.size(); i++)
        {
            decor[i].draw(window);
        }

        sf::RectangleShape veil(sf::Vector2f(WINDOW_W, WINDOW_H));
        veil.setFillColor(sf::Color(0, 0, 0, 120));
        window.draw(veil);

        if (page == PAGE_MAIN) drawMain(window);
        else                   drawHelp(window);
    }
};
