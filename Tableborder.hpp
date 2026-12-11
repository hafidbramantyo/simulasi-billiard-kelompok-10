#pragma once

#include <SFML/Graphics.hpp>

class TableBorder
{
private:
    sf::Vector2f position;
    float width;
    float height;

public:
    TableBorder()
    {
        position = sf::Vector2f(0, 0);
        width = 0;
        height = 0;
    }

    TableBorder(sf::Vector2f pos, float w, float h)
    {
        position = pos;
        width = w;
        height = h;
    }

    // Menggambar dinding sebagai bantalan hijau dengan tepi menyala
    void draw(sf::RenderWindow& window)
    {
        sf::RectangleShape wall;

        wall.setPosition(position);
        wall.setSize(sf::Vector2f(width, height));

        wall.setFillColor(sf::Color(14, 88, 52));
        wall.setOutlineThickness(-2);
        wall.setOutlineColor(sf::Color(40, 140, 92));

        window.draw(wall);
    }

    // Mengecek apakah titik berada di area dinding
    bool hasIntersected(sf::Vector2f point)
    {
        if (point.x >= position.x &&
            point.x <= position.x + width &&
            point.y >= position.y &&
            point.y <= position.y + height)
        {
            return true;
        }

        return false;
    }

    // Menentukan apakah objek terkena dinding
    bool hitBy(sf::Vector2f point)
    {
        return hasIntersected(point);
    }
};
