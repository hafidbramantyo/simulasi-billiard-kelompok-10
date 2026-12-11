#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include "Utils.hpp"
#include "Tableborder.hpp"
#include "Pocket.hpp"

using namespace std;

class PoolTable
{
private:
    float width;
    float height;

    sf::RectangleShape table;

    vector<TableBorder> walls;
    vector<Pocket> holes;

public:

    PoolTable()
    {
        width = 900;
        height = 500;

        initializeTable();
    }

    // Membuat meja, dinding, dan lubang
    void initializeTable()
    {
        table.setPosition(100, 100);
        table.setSize(sf::Vector2f(width, height));
        table.setFillColor(sf::Color(20, 120, 70));

        walls.push_back(TableBorder(sf::Vector2f(80, 80),   940, 20));  // atas
        walls.push_back(TableBorder(sf::Vector2f(80, 600),  940, 20));  // bawah
        walls.push_back(TableBorder(sf::Vector2f(80, 80),   20, 540));  // kiri
        walls.push_back(TableBorder(sf::Vector2f(1000, 80), 20, 540));  // kanan

        holes.push_back(Pocket(sf::Vector2f(100, 100),  25));  // kiri atas
        holes.push_back(Pocket(sf::Vector2f(550, 100),  25));  // tengah atas
        holes.push_back(Pocket(sf::Vector2f(1000, 100), 25));  // kanan atas
        holes.push_back(Pocket(sf::Vector2f(100, 600),  25));  // kiri bawah
        holes.push_back(Pocket(sf::Vector2f(550, 600),  25));  // tengah bawah
        holes.push_back(Pocket(sf::Vector2f(1000, 600), 25));  // kanan bawah
    }

    // Area permukaan meja (dipakai bola untuk memantul sementara)
    sf::FloatRect getPlayArea()
    {
        return sf::FloatRect(100, 100, width, height);
    }

    // Posisi awal bola putih (head spot), sama dengan M12: (300, 350)
    sf::Vector2f getHeadSpot()
    {
        return sf::Vector2f(300, 100 + height / 2.0f);
    }

    // M14: indeks lubang yang berisi titik p, atau -1 bila tidak ada
    int getPocketAt(sf::Vector2f p)
    {
        for (int i = 0; i < holes.size(); i++)
        {
            if (holes[i].hitBy(p)) return i;
        }

        return -1;
    }

    // M14: posisi pusat lubang ke-i
    sf::Vector2f getPocketPosition(int i)
    {
        return holes[i].getPosition();
    }

    // Menggambar seluruh meja
    void draw(sf::RenderWindow& window)
    {
        // Bayangan meja di lantai
        sf::RectangleShape shadow(sf::Vector2f(width + 80, height + 80));
        shadow.setPosition(68, 74);
        shadow.setFillColor(sf::Color(0, 0, 0, 90));
        window.draw(shadow);

        // Rangka kayu (gradasi atas terang -> bawah gelap)
        window.draw(makeGradient(60, 60, width + 80, height + 80,
                                 sf::Color(138, 84, 44), sf::Color(82, 45, 21)));

        sf::RectangleShape frameLine(sf::Vector2f(width + 80, height + 80));
        frameLine.setPosition(60, 60);
        frameLine.setFillColor(sf::Color::Transparent);
        frameLine.setOutlineThickness(-3);
        frameLine.setOutlineColor(sf::Color(48, 26, 11));
        window.draw(frameLine);

        // Garis tepi dalam rangka
        sf::RectangleShape bevel(sf::Vector2f(width + 44, height + 44));
        bevel.setPosition(78, 78);
        bevel.setFillColor(sf::Color::Transparent);
        bevel.setOutlineThickness(2);
        bevel.setOutlineColor(sf::Color(60, 34, 16));
        window.draw(bevel);

        window.draw(table);

        float cx = 100 + width / 2.0f;
        float cy = 100 + height / 2.0f;
        sf::Color light(36, 154, 94);
        sf::Color dark(12, 92, 54);

        sf::VertexArray felt(sf::TrianglesFan, 6);
        felt[0] = sf::Vertex(sf::Vector2f(cx, cy), light);
        felt[1] = sf::Vertex(sf::Vector2f(100, 100), dark);
        felt[2] = sf::Vertex(sf::Vector2f(100 + width, 100), dark);
        felt[3] = sf::Vertex(sf::Vector2f(100 + width, 100 + height), dark);
        felt[4] = sf::Vertex(sf::Vector2f(100, 100 + height), dark);
        felt[5] = sf::Vertex(sf::Vector2f(100, 100), dark);
        window.draw(felt);

        sf::Vector2f head = getHeadSpot();

        sf::RectangleShape headString(sf::Vector2f(2, height));
        headString.setPosition(head.x - 1, 100);
        headString.setFillColor(sf::Color(255, 255, 255, 40));
        window.draw(headString);

        sf::CircleShape headSpot(3);
        headSpot.setOrigin(3, 3);
        headSpot.setPosition(head);
        headSpot.setFillColor(sf::Color(255, 255, 255, 90));
        window.draw(headSpot);

        for (int i = 0; i < walls.size(); i++)
        {
            walls[i].draw(window);
        }

        sf::CircleShape diamond(4, 4);
        diamond.setOrigin(4, 4);
        diamond.setFillColor(sf::Color(238, 226, 184));

        for (int k = 1; k < 8; k++)
        {
            if (k == 4) continue;                       // posisi lubang tengah

            float x = 100 + width * k / 8.0f;
            diamond.setPosition(x, 69);
            window.draw(diamond);
            diamond.setPosition(x, 631);
            window.draw(diamond);
        }

        for (int k = 1; k < 4; k++)
        {
            float y = 100 + height * k / 4.0f;
            diamond.setPosition(69, y);
            window.draw(diamond);
            diamond.setPosition(1031, y);
            window.draw(diamond);
        }

        for (int i = 0; i < holes.size(); i++)
        {
            holes[i].draw(window);
        }
    }
};
