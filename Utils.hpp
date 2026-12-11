#pragma once

#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <string>
#include <sstream>

using namespace std;

const float PI = 3.14159265f;
const float WINDOW_W = 1100;
const float WINDOW_H = 760;

inline float vecLength(sf::Vector2f v)
{
    return sqrt((v.x * v.x) + (v.y * v.y));
}

inline sf::Vector2f vecNormalize(sf::Vector2f v)
{
    float len = vecLength(v);

    if (len == 0)
    {
        return sf::Vector2f(1, 0);
    }

    return sf::Vector2f(v.x / len, v.y / len);
}


inline float randomFloat(float a, float b)
{
    return a + (b - a) * (rand() / (float)RAND_MAX);
}

inline string intToString(int value)
{
    stringstream ss;
    ss << value;
    return ss.str();
}

inline sf::Color mixColor(sf::Color a, sf::Color b, float t)
{
    if (t < 0) t = 0;
    if (t > 1) t = 1;

    return sf::Color(
        (sf::Uint8)(a.r + (b.r - a.r) * t),
        (sf::Uint8)(a.g + (b.g - a.g) * t),
        (sf::Uint8)(a.b + (b.b - a.b) * t),
        (sf::Uint8)(a.a + (b.a - a.a) * t));
}

// Persegi dengan gradasi warna vertikal (atas -> bawah)
inline sf::VertexArray makeGradient(float x, float y, float w, float h,
                                    sf::Color top, sf::Color bottom)
{
    sf::VertexArray v(sf::Quads, 4);

    v[0] = sf::Vertex(sf::Vector2f(x,     y),     top);
    v[1] = sf::Vertex(sf::Vector2f(x + w, y),     top);
    v[2] = sf::Vertex(sf::Vector2f(x + w, y + h), bottom);
    v[3] = sf::Vertex(sf::Vector2f(x,     y + h), bottom);

    return v;
}

// Mencari font yang tersedia. Urutan: folder program dulu, lalu font sistem.
// Jika ingin pasti tampil sama di semua komputer, letakkan "font.ttf"
// di folder yang sama dengan program.
inline bool loadDefaultFont(sf::Font& font)
{
    const char* paths[] =
    {
        "font.ttf",
        "arial.ttf",
        "assets/font.ttf",
        "assets/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/Library/Fonts/Arial.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf"
    };

    int count = sizeof(paths) / sizeof(paths[0]);

    for (int i = 0; i < count; i++)
    {
        if (font.loadFromFile(paths[i]))
        {
            return true;
        }
    }

    return false;
}

// Menggambar teks. centered = true -> (x, y) adalah titik tengah teks,
// centered = false -> (x, y) adalah pojok kiri atas teks.
inline void drawText(sf::RenderWindow& window, const sf::Font* font,
                     const string& str, unsigned int size,
                     float x, float y, sf::Color col,
                     bool centered = false, bool bold = false)
{
    if (font == NULL)
    {
        return;
    }

    sf::Text t;
    t.setFont(*font);
    t.setString(str);
    t.setCharacterSize(size);
    t.setFillColor(col);

    if (bold)
    {
        t.setStyle(sf::Text::Bold);
    }

    sf::FloatRect b = t.getLocalBounds();

    if (centered)
    {
        t.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
    }
    else
    {
        t.setOrigin(b.left, b.top);
    }

    t.setPosition(x, y);
    window.draw(t);
}
