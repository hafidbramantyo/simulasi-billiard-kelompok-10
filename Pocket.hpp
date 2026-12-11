#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>

using namespace std;

class Pocket
{
private:
    sf::Vector2f position;
    float radius;

public:
    Pocket()
    {
        position = sf::Vector2f(0, 0);
        radius = 0;
    }

    Pocket(sf::Vector2f pos, float r)
    {
        position = pos;
        radius = r;
    }

    void draw(sf::RenderWindow& window)
    {
        sf::CircleShape rim(radius + 5);
        rim.setOrigin(radius + 5, radius + 5);
        rim.setPosition(position);
        rim.setFillColor(sf::Color(55, 32, 15));
        rim.setOutlineThickness(2);
        rim.setOutlineColor(sf::Color(185, 145, 60));
        window.draw(rim);

        sf::CircleShape hole(radius);
        hole.setOrigin(radius, radius);
        hole.setPosition(position);
        hole.setFillColor(sf::Color(18, 18, 18));
        window.draw(hole);

        sf::CircleShape depth(radius * 0.72f);
        depth.setOrigin(radius * 0.72f, radius * 0.72f);
        depth.setPosition(position.x, position.y + 2);
        depth.setFillColor(sf::Color(0, 0, 0));
        window.draw(depth);
    }

    bool hasIntersected(sf::Vector2f point)
    {
        float dx = point.x - position.x;
        float dy = point.y - position.y;

        float distance = sqrt((dx * dx) + (dy * dy));

        if (distance <= radius)
        {
            return true;
        }

        return false;
    }

    bool hitBy(sf::Vector2f point)
    {
        return hasIntersected(point);
    }

    sf::Vector2f getPosition() { return position; }
    float getRadius()          { return radius; }
};
