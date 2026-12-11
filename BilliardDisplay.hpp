#pragma once

#include <SFML/Graphics.hpp>
#include <iostream>
#include "Utils.hpp"
#include "PlayerInput.hpp"
#include "Lobby.hpp"
#include "GameController.hpp"

using namespace std;

enum Screen
{
    SCREEN_LOBBY,
    SCREEN_GAME
};

class BilliardDisplay
{
private:
    sf::RenderWindow window;
    sf::Font font;                
    bool fontLoaded;

    PlayerInput input;
    Lobby lobby;
    GameController game;
    Screen screen;

public:
    BilliardDisplay()
    {
        screen = SCREEN_LOBBY;

        fontLoaded = loadDefaultFont(font);

        if (!fontLoaded)
        {
            cout << "PERINGATAN: font tidak ditemukan. Letakkan file "
                 << "font.ttf di folder program agar teks tampil." << endl;
        }

        sf::Font* f = fontLoaded ? &font : NULL;

        lobby.initialize(f);
        game.initialize(f);
    }

    void createWindow()
    {
        sf::ContextSettings settings;
        settings.antialiasingLevel = 8;

        window.create(sf::VideoMode((unsigned int)WINDOW_W, (unsigned int)WINDOW_H),
                      "Simulasi Billiard - Kelompok 10",
                      sf::Style::Titlebar | sf::Style::Close,
                      settings);

        window.setFramerateLimit(60);
    }

    void processEvents()
    {
        sf::Event event;

        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
            }
            else
            {
                input.handleEvent(event, window);
            }
        }
    }

    void update(float dt)
    {
        if (screen == SCREEN_LOBBY)
        {
            LobbyAction action = lobby.update(dt, input);

            if (action == LOBBY_START)
            {
                game.resetBalls();
                screen = SCREEN_GAME;
            }
            else if (action == LOBBY_EXIT)
            {
                window.close();
            }
        }
        else
        {
            if (input.wasBackPressed())
            {
                lobby.reset();
                screen = SCREEN_LOBBY;
            }
            else
            {
                game.update(dt, input);
            }
        }
    }

    void render()
    {
        window.clear(sf::Color(12, 28, 26));

        if (screen == SCREEN_LOBBY)
        {
            lobby.draw(window);
        }
        else
        {
            window.draw(makeGradient(0, 0, WINDOW_W, WINDOW_H,
                                     sf::Color(26, 44, 42), sf::Color(10, 18, 20)));
            game.draw(window);
        }

        window.display();
    }

    void run()
    {
        createWindow();

        sf::Clock clock;

        while (window.isOpen())
        {
            float dt = clock.restart().asSeconds();

            if (dt > 0.033f) dt = 0.033f;    // cegah lompatan besar bila jendela tertahan

            processEvents();
            update(dt);
            render();

            input.endFrame();
        }
    }
};
