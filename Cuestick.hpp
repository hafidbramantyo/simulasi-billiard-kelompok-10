#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include "Utils.hpp"

using namespace std;

class CueStick
{
private:
    sf::Vector2f position;     
    sf::Vector2f direction;   
    float energy;              
    float maxEnergy;

    float length;              
    float tipWidth;            
    float buttWidth;           
    float gap;                 
    float guideLength;         

    sf::ConvexShape makePart(float t0, float t1, sf::Color col, float pull)
    {
        sf::Vector2f normal(-direction.y, direction.x);
        sf::Vector2f tip = position - direction * (gap + pull);

        float w0 = (tipWidth + (buttWidth - tipWidth) * (t0 / length)) / 2.0f;
        float w1 = (tipWidth + (buttWidth - tipWidth) * (t1 / length)) / 2.0f;

        sf::Vector2f p0 = tip - direction * t0;
        sf::Vector2f p1 = tip - direction * t1;

        sf::ConvexShape part;
        part.setPointCount(4);
        part.setPoint(0, p0 + normal * w0);
        part.setPoint(1, p1 + normal * w1);
        part.setPoint(2, p1 - normal * w1);
        part.setPoint(3, p0 - normal * w0);
        part.setFillColor(col);

        return part;
    }

public:
    CueStick()
    {
        position = sf::Vector2f(0, 0);
        direction = sf::Vector2f(1, 0);
        energy = 0;
        maxEnergy = 100;

        length = 380;
        tipWidth = 5;
        buttWidth = 14;
        gap = 18;
        guideLength = 260;
    }

    void setPosition(sf::Vector2f pos)
    {
        position = pos;
    }

    void setDirection(sf::Vector2f target)
    {
        sf::Vector2f d = target - position;

        if (vecLength(d) > 1.0f)
        {
            direction = vecNormalize(d);
        }
    }

    void setEnergy(float e)
    {
        if (e < 0)         e = 0;
        if (e > maxEnergy) e = maxEnergy;

        energy = e;
    }

    void setGuideLength(float len)
    {
        if (len < 0) len = 0;
        guideLength = len;
    }

    float getEnergy()        { return energy; }
    float getMaxEnergy()     { return maxEnergy; }
    sf::Vector2f getDirection() { return direction; }

    sf::Vector2f getShotVelocity()
    {
        return direction * (energy * 12.0f);
    }

    bool hasIntersected(sf::Vector2f point)
    {
        float pull = (energy / maxEnergy) * 60.0f;
        sf::Vector2f tip = position - direction * (gap + pull);
        sf::Vector2f rel = point - tip;

        float t = -(rel.x * direction.x + rel.y * direction.y);
        if (t < 0 || t > length) return false;

        float side = fabs(rel.x * (-direction.y) + rel.y * direction.x);
        float halfW = (tipWidth + (buttWidth - tipWidth) * (t / length)) / 2.0f;

        return side <= halfW;
    }

    void draw(sf::RenderWindow& window)
    {
        float pull = (energy / maxEnergy) * 60.0f;

        for (float d = 22; d < guideLength; d += 14)
        {
            sf::CircleShape dot(1.8f);
            dot.setOrigin(1.8f, 1.8f);
            dot.setPosition(position + direction * d);
            dot.setFillColor(sf::Color(255, 255, 255, 150));
            window.draw(dot);
        }

        sf::ConvexShape shadow = makePart(0, length, sf::Color(0, 0, 0, 60), pull);
        shadow.move(4, 5);
        window.draw(shadow);

        window.draw(makePart(0,   7,            sf::Color(70, 130, 200), pull)); // ujung kapur
        window.draw(makePart(7,   26,           sf::Color(240, 240, 235), pull)); // ferrule
        window.draw(makePart(26,  length * 0.62f, sf::Color(222, 184, 120), pull)); // batang kayu terang
        window.draw(makePart(length * 0.62f, length * 0.66f, sf::Color(200, 160, 40), pull)); // cincin emas
        window.draw(makePart(length * 0.66f, length - 12, sf::Color(95, 50, 25), pull)); // pangkal gelap
        window.draw(makePart(length - 12, length, sf::Color(30, 30, 30), pull)); // karet ujung
    }
};
