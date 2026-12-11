#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <string>
#include <sstream>
#include "Utils.hpp"

using namespace std;

class PoolBall
{
private:
    sf::CircleShape ball;      
    sf::Vector2f velocity;     

    sf::Color color;           
    int number;                
    bool striped;              

    sf::Text label;            
    bool hasFont;

    float orient[9];           
    float spinZ;               
    int   orthoCounter;       
    bool  dirty;               
    bool  textureReady;
    sf::Image   image;         
    sf::Texture texture;

    static const int SUPERSAMPLE = 3;

    void rotateOrientation(float ax, float ay, float az, float angle)
    {
        float len = sqrt(ax * ax + ay * ay + az * az);
        if (len < 0.000001f) return;

        ax /= len; ay /= len; az /= len;

        float c = cos(angle);
        float s = sin(angle);
        float t = 1.0f - c;

        float K[9] =
        {
            t * ax * ax + c,       t * ax * ay - s * az,  t * ax * az + s * ay,
            t * ax * ay + s * az,  t * ay * ay + c,       t * ay * az - s * ax,
            t * ax * az - s * ay,  t * ay * az + s * ax,  t * az * az + c
        };

        float N[9];

        for (int i = 0; i < 3; i++)
        {
            for (int j = 0; j < 3; j++)
            {
                N[i * 3 + j] = K[i * 3 + 0] * orient[0 * 3 + j]
                             + K[i * 3 + 1] * orient[1 * 3 + j]
                             + K[i * 3 + 2] * orient[2 * 3 + j];
            }
        }

        for (int i = 0; i < 9; i++)
        {
            orient[i] = N[i];
        }

        orthoCounter++;

        if (orthoCounter >= 30)
        {
            orthoCounter = 0;
            orthonormalize();
        }
    }

    void orthonormalize()
    {
        float l0 = sqrt(orient[0] * orient[0] + orient[1] * orient[1] + orient[2] * orient[2]);
        for (int i = 0; i < 3; i++) orient[i] /= l0;

        float d = orient[0] * orient[3] + orient[1] * orient[4] + orient[2] * orient[5];
        for (int i = 0; i < 3; i++) orient[3 + i] -= d * orient[i];

        float l1 = sqrt(orient[3] * orient[3] + orient[4] * orient[4] + orient[5] * orient[5]);
        for (int i = 0; i < 3; i++) orient[3 + i] /= l1;

        orient[6] = orient[1] * orient[5] - orient[2] * orient[4];
        orient[7] = orient[2] * orient[3] - orient[0] * orient[5];
        orient[8] = orient[0] * orient[4] - orient[1] * orient[3];
    }

    void renderTexture()
    {
        float r = ball.getRadius();
        int S = (int)(2 * r * SUPERSAMPLE + 0.5f);

        if (!textureReady)
        {
            image.create(S, S, sf::Color(0, 0, 0, 0));
            texture.create(S, S);
            texture.setSmooth(true);
            textureReady = true;
        }

        float half = S / 2.0f;

        const float Lx = -0.451f, Ly = -0.551f, Lz = -0.702f;
        const float Hx = -0.244f, Hy = -0.299f, Hz = -0.923f;

        float baseR = color.r, baseG = color.g, baseB = color.b;
        float stripR = 245, stripG = 245, stripB = 235;

        for (int y = 0; y < S; y++)
        {
            for (int x = 0; x < S; x++)
            {
                float u = (x + 0.5f - half) / half;
                float v = (y + 0.5f - half) / half;
                float rho2 = u * u + v * v;

                if (rho2 >= 1.0f)
                {
                    image.setPixel(x, y, sf::Color(0, 0, 0, 0));
                    continue;
                }

                float rho = sqrt(rho2);
                float w = sqrt(1.0f - rho2);

                float px = u, py = v, pz = -w;

                float qx = orient[0] * px + orient[3] * py + orient[6] * pz;
                float qy = orient[1] * px + orient[4] * py + orient[7] * pz;
                float qz = orient[2] * px + orient[5] * py + orient[8] * pz;

                float cr, cg, cb;

                if (striped)
                {
                    if (fabs(qx) < 0.58f) { cr = baseR;  cg = baseG;  cb = baseB;  }
                    else                  { cr = stripR; cg = stripG; cb = stripB; }
                }
                else
                {
                    cr = baseR; cg = baseG; cb = baseB;
                }

                if (number > 0)
                {
                    if (fabs(qz) > 0.84f)
                    {
                        cr = 250; cg = 250; cb = 250;
                    }
                }
                else
                {
                    if (fabs(qx) > 0.97f || fabs(qy) > 0.97f || fabs(qz) > 0.97f)
                    {
                        cr = 210; cg = 40; cb = 40;
                    }
                }

                float diffuse = px * Lx + py * Ly + pz * Lz;
                if (diffuse < 0) diffuse = 0;

                float hd = px * Hx + py * Hy + pz * Hz;
                float spec = 0;
                if (hd > 0) spec = pow(hd, 36.0f) * 0.55f * 255.0f;

                float shade = 0.40f + 0.70f * diffuse;

                float fr = cr * shade + spec;
                float fg = cg * shade + spec;
                float fb = cb * shade + spec;

                if (fr > 255) fr = 255;
                if (fg > 255) fg = 255;
                if (fb > 255) fb = 255;

                float alpha = (1.0f - rho) * half;
                if (alpha > 1) alpha = 1;

                image.setPixel(x, y, sf::Color((sf::Uint8)fr, (sf::Uint8)fg,
                                               (sf::Uint8)fb, (sf::Uint8)(alpha * 255)));
            }
        }

        texture.update(image);
        dirty = false;
    }

public:
    PoolBall(float radius, sf::Vector2f position, sf::Color col,
             int num = 0, bool isStriped = false)
    {
        color = col;
        number = num;
        striped = isStriped;
        hasFont = false;
        velocity = sf::Vector2f(0, 0);
        float a = randomFloat(0, 2 * PI);
        orient[0] = cos(a); orient[1] = -sin(a); orient[2] = 0;
        orient[3] = sin(a); orient[4] =  cos(a); orient[5] = 0;
        orient[6] = 0;      orient[7] = 0;       orient[8] = 1;
        spinZ = 0;
        orthoCounter = 0;
        dirty = true;
        textureReady = false;

        ball.setRadius(radius);
        ball.setOrigin(radius, radius);
        ball.setPosition(position);

        if (striped)
        {
            ball.setFillColor(sf::Color(245, 245, 235));
        }
        else
        {
            ball.setFillColor(color);
        }

        ball.setOutlineThickness(1);
        ball.setOutlineColor(sf::Color(0, 0, 0, 120));
    }

    void setFont(const sf::Font& font)
    {
        label.setFont(font);
        stringstream ss;
        ss << number;
        label.setString(ss.str());

        label.setCharacterSize((unsigned int)(ball.getRadius() * 0.75f));
        label.setStyle(sf::Text::Bold);
        label.setFillColor(sf::Color::Black);

        hasFont = true;
    }

    void update(float dt)
    {
        ball.move(velocity * dt);
        float r = ball.getRadius();
        float wx = velocity.y / r;
        float wy = -velocity.x / r;
        float wz = spinZ;
        float wlen = sqrt(wx * wx + wy * wy + wz * wz);

        if (wlen > 0.01f)
        {
            rotateOrientation(wx, wy, wz, wlen * dt);
            dirty = true;
        }

        spinZ -= spinZ * (1.4f * dt);
        if (fabs(spinZ) < 0.05f) spinZ = 0;

        velocity -= velocity * (0.9f * dt);

        if (vecLength(velocity) < 4.0f)
        {
            velocity = sf::Vector2f(0, 0);
        }
    }
    void bounceInside(sf::FloatRect area)
    {
        float r = ball.getRadius();
        sf::Vector2f p = ball.getPosition();

        const float wallSpin = 0.40f;

        if (p.x - r < area.left)
        {
            p.x = area.left + r;
            if (velocity.x < 0) spinZ += wallSpin * velocity.y / r;
            velocity.x = -velocity.x;
        }
        if (p.x + r > area.left + area.width)
        {
            p.x = area.left + area.width - r;
            if (velocity.x > 0) spinZ -= wallSpin * velocity.y / r;
            velocity.x = -velocity.x;
        }
        if (p.y - r < area.top)
        {
            p.y = area.top + r;
            if (velocity.y < 0) spinZ -= wallSpin * velocity.x / r;
            velocity.y = -velocity.y;
        }
        if (p.y + r > area.top + area.height)
        {
            p.y = area.top + area.height - r;
            if (velocity.y > 0) spinZ += wallSpin * velocity.x / r;
            velocity.y = -velocity.y;
        }

        if (spinZ > 40) spinZ = 40;
        if (spinZ < -40) spinZ = -40;

        ball.setPosition(p);
    }
    void draw(sf::RenderWindow& window)
    {
        float r = ball.getRadius();
        sf::Vector2f pos = ball.getPosition();

        sf::CircleShape shadow(r);
        shadow.setOrigin(r, r);
        shadow.setPosition(pos.x + 3, pos.y + 4);
        shadow.setFillColor(sf::Color(0, 0, 0, 70));
        window.draw(shadow);

        if (dirty || !textureReady)
        {
            renderTexture();
        }

        sf::Sprite sprite(texture);
        float S = (float)texture.getSize().x;
        sprite.setOrigin(S / 2.0f, S / 2.0f);
        sprite.setScale(2 * r / S, 2 * r / S);
        sprite.setPosition(pos);
        window.draw(sprite);

        if (number > 0 && hasFont)
        {
            float textAngle = atan2(orient[4], orient[1]) - PI / 2.0f;

            for (int side = -1; side <= 1; side += 2)
            {
                float vx = side * (-orient[2]);
                float vy = side * (-orient[5]);
                float vz = side * (-orient[8]);
                float f = -vz;                       // 1 = menghadap pemain

                if (f > 0.4f)
                {
                    float a = (f - 0.4f) / 0.35f;
                    if (a > 1) a = 1;

                    sf::FloatRect b = label.getLocalBounds();
                    label.setOrigin(b.left + b.width / 2.0f,
                                    b.top + b.height / 2.0f);
                    label.setPosition(pos.x + vx * r, pos.y + vy * r);
                    label.setScale(f, f);
                    label.setRotation(textAngle * 180.0f / PI);
                    label.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)(a * 255)));
                    window.draw(label);
                }
            }
        }
    }

    bool hasIntersected(sf::Vector2f point)
    {
        sf::Vector2f d = point - ball.getPosition();
        return vecLength(d) <= ball.getRadius();
    }

    bool hitBy(sf::Vector2f point)
    {
        return hasIntersected(point);
    }

    bool hasIntersected(PoolBall& other)
    {
        sf::Vector2f d = other.ball.getPosition() - ball.getPosition();
        float minDist = ball.getRadius() + other.ball.getRadius();

        return (d.x * d.x + d.y * d.y) < (minDist * minDist);
    }

    bool hitBy(PoolBall& other)
    {
        if (!hasIntersected(other))
        {
            return false;
        }

        sf::Vector2f delta = other.ball.getPosition() - ball.getPosition();
        float dist = vecLength(delta);
        float minDist = ball.getRadius() + other.ball.getRadius();
        sf::Vector2f n = vecNormalize(delta);
        float overlap = minDist - dist;
        ball.move(n * (-overlap / 2.0f));
        other.ball.move(n * (overlap / 2.0f));

        sf::Vector2f rv = velocity - other.velocity;
        float vn = rv.x * n.x + rv.y * n.y;

        if (vn <= 0)
        {
            return true;
        }

        const float restitution = 0.95f;
        float j = vn * (1.0f + restitution) / 2.0f;

        velocity -= n * j;
        other.velocity += n * j;

        sf::Vector2f t(-n.y, n.x);
        float vt = rv.x * t.x + rv.y * t.y;

        const float mu = 0.12f;
        float ft = vt * 0.5f;
        float maxFt = mu * vn;

        if (ft > maxFt)  ft = maxFt;
        if (ft < -maxFt) ft = -maxFt;

        float dSpin = -2.5f * ft / ball.getRadius();

        spinZ += dSpin;
        other.spinZ += dSpin;

        if (spinZ > 40) spinZ = 40;
        if (spinZ < -40) spinZ = -40;
        if (other.spinZ > 40) other.spinZ = 40;
        if (other.spinZ < -40) other.spinZ = -40;

        return true;
    }

    void setPosition(sf::Vector2f pos)  { ball.setPosition(pos); }
    void setVelocity(sf::Vector2f vel)  { velocity = vel; }

    sf::Vector2f getPosition() { return ball.getPosition(); }
    sf::Vector2f getVelocity() { return velocity; }
    float getRadius()          { return ball.getRadius(); }
    int getNumber()            { return number; }
    bool isMoving()            { return vecLength(velocity) > 0; }

    // M14: dipakai untuk menampilkan bola yang sudah masuk lubang
    sf::Color getColor()       { return color; }
    bool isStriped()           { return striped; }
};


inline bool anyBallMoving(vector<PoolBall>& balls)
{
    for (int i = 0; i < balls.size(); i++)
    {
        if (balls[i].isMoving())
        {
            return true;
        }
    }

    return false;
}

inline void handleBallCollisions(vector<PoolBall>& balls)
{
    for (int i = 0; i < balls.size(); i++)
    {
        for (int j = i + 1; j < balls.size(); j++)
        {
            balls[i].hitBy(balls[j]);
        }
    }
}

inline vector<PoolBall> createBalls(float radius, sf::Font* font)
{
    vector<PoolBall> balls;

    // Warna standar bola 1-8 (9-15 memakai warna 1-7)
    sf::Color colors[9] =
    {
        sf::Color(255, 255, 255),   // 0 putih (tidak dipakai bernomor)
        sf::Color(250, 205, 0),     // 1 kuning
        sf::Color(0, 70, 200),      // 2 biru
        sf::Color(225, 30, 30),     // 3 merah
        sf::Color(110, 40, 150),    // 4 ungu
        sf::Color(255, 125, 0),     // 5 oranye
        sf::Color(0, 130, 60),      // 6 hijau
        sf::Color(130, 20, 20),     // 7 marun
        sf::Color(15, 15, 15)       // 8 hitam
    };

    // Susunan segitiga (baris 1 sampai 5), bola 8 di tengah
    int rack[15] = { 1,
                     9, 2,
                     10, 8, 3,
                     11, 4, 12, 5,
                     6, 13, 7, 14, 15 };

    // Posisi puncak segitiga di sisi kanan meja
    float apexX = 700;
    float centerY = 350;

    float dx = sqrt(3.0f) * radius + 0.5f;
    float dy = 2 * radius + 0.5f;

    int index = 0;

    for (int row = 0; row < 5; row++)
    {
        for (int col = 0; col <= row; col++)
        {
            int num = rack[index++];

            sf::Vector2f pos(
                apexX + row * dx,
                centerY + (col - row / 2.0f) * dy
            );

            bool isStripe = (num >= 9);
            sf::Color c = isStripe ? colors[num - 8] : colors[num];

            PoolBall b(radius, pos, c, num, isStripe);

            if (font != NULL)
            {
                b.setFont(*font);
            }

            balls.push_back(b);
        }
    }

    return balls;
}
