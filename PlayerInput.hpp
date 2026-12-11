#pragma once

#include <SFML/Graphics.hpp>

class PlayerInput
{
private:
    sf::Vector2f mousePosition;

    bool leftDown;
    bool leftPressed;
    bool leftReleased;
    bool cancelPressed;
    bool backPressed;
    bool resetPressed;
    bool enterPressed;
    bool infoPressed;

public:
    PlayerInput()
    {
        mousePosition = sf::Vector2f(0, 0);
        leftDown = false;
        endFrame();
    }

    void handleEvent(const sf::Event& event, sf::RenderWindow& window)
    {
        if (event.type == sf::Event::MouseMoved)
        {
            mousePosition = window.mapPixelToCoords(
                sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        }
        else if (event.type == sf::Event::MouseButtonPressed)
        {
            mousePosition = window.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

            if (event.mouseButton.button == sf::Mouse::Left)
            {
                leftDown = true;
                leftPressed = true;
            }
            else if (event.mouseButton.button == sf::Mouse::Right)
            {
                cancelPressed = true;
            }
        }
        else if (event.type == sf::Event::MouseButtonReleased)
        {
            if (event.mouseButton.button == sf::Mouse::Left)
            {
                leftDown = false;
                leftReleased = true;
            }
        }
        else if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Escape) backPressed = true;
            if (event.key.code == sf::Keyboard::R)      resetPressed = true;
            if (event.key.code == sf::Keyboard::Return) enterPressed = true;
            if (event.key.code == sf::Keyboard::Tab)    infoPressed = true;
        }
        else if (event.type == sf::Event::LostFocus)
        {
            // Jendela kehilangan fokus: batalkan pukulan yang sedang diisi
            leftDown = false;
            cancelPressed = true;
        }
    }

    void endFrame()
    {
        leftPressed = false;
        leftReleased = false;
        cancelPressed = false;
        backPressed = false;
        resetPressed = false;
        enterPressed = false;
        infoPressed = false;
    }

    sf::Vector2f getMousePosition() { return mousePosition; }

    bool isLeftDown()       { return leftDown; }
    bool wasLeftPressed()   { return leftPressed; }
    bool wasLeftReleased()  { return leftReleased; }
    bool wasCancelPressed() { return cancelPressed; }
    bool wasBackPressed()   { return backPressed; }
    bool wasResetPressed()  { return resetPressed; }
    bool wasEnterPressed()  { return enterPressed; }
    bool wasInfoPressed()   { return infoPressed; }
};
