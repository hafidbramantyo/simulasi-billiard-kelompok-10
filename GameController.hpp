#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include "Utils.hpp"
#include "Poolball.hpp"
#include "Pooltable.hpp"
#include "Cuestick.hpp"
#include "PlayerInput.hpp"
#include "RotationRules.hpp"

using namespace std;

const float BALL_RADIUS   = 12.0f;
const int   SUB_STEPS     = 4;        
const float CHARGE_SPEED  = 55.0f;    
const float STRIKE_SPEED  = 450.0f;   
const float MIN_ENERGY    = 3.0f;     

const int   OBJECT_BALLS     = 15;      
const float POCKET_FALL_TIME = 0.30f;   
const float MESSAGE_TIME     = 2.5f;    

const float FOOT_SPOT_X      = 700.0f;
const float FOOT_SPOT_Y      = 350.0f;

enum GameState
{
    AIMING,     
    CHARGING,   
    STRIKING,   
    ROLLING,    
    FINISHED    
};

struct PocketedBall
{
    int number;
    sf::Color color;
    bool striped;
};

struct PocketAnim
{
    sf::Vector2f from;
    sf::Vector2f to;
    sf::Color color;
    float t;           // 0 -> 1
};

class GameController
{
private:
    PoolTable table;
    CueStick cue;
    vector<PoolBall> balls;        
    sf::Font* font;

    GameState state;
    sf::Vector2f shotVelocity;     

    int shotCount;
    bool showInfo;                
    float clockTime;

    sf::Vector2f ghostPos;
    bool ghostHitsBall;
    sf::Vector2f targetDir;

    vector<PocketedBall> pocketed;   
    vector<PocketAnim> falling;      
    bool cueInPocket;                
    int foulCount;
    string message;
    float messageTimer;
    bool messageIsFoul;

    RotationRules rules;
    string endReason;                

    void fireShot()
    {
        balls[0].setVelocity(shotVelocity);
        cue.setEnergy(0);
        shotCount++;
        rules.beginShot();          
        state = ROLLING;
    }

    void showMessage(const string& text, bool foul)
    {
        message = text;
        messageIsFoul = foul;
        messageTimer = MESSAGE_TIME;
    }

    void pocketBall(int index, int pocketIndex)
    {
        PocketAnim a;
        a.from = balls[index].getPosition();
        a.to = table.getPocketPosition(pocketIndex);
        a.color = balls[index].getColor();
        a.t = 0;
        falling.push_back(a);

        if (index == 0)
        {
            cueInPocket = true;
            balls[0].setVelocity(sf::Vector2f(0, 0));
            rules.registerScratch();  
            showMessage("FOUL!  Bola putih masuk lubang", true);
        }
        else
        {
            PocketedBall p;
            p.number = balls[index].getNumber();
            p.color = balls[index].getColor();
            p.striped = balls[index].isStriped();
            pocketed.push_back(p);
            rules.registerPocketed(p.number);

            showMessage("Bola " + intToString(p.number) + " masuk lubang!", false);
            balls.erase(balls.begin() + index);
        }
    }

    void resolveCollisions()
    {
        int first = cueInPocket ? 1 : 0;

        for (int i = first; i < balls.size(); i++)
        {
            for (int j = i + 1; j < balls.size(); j++)
            {
                if (balls[i].hitBy(balls[j]) && i == 0)
                {
                    string violation = rules.registerCueContact(balls[j].getNumber());

                    if (violation != "")
                    {
                        showMessage("FOUL!  " + violation, true);
                    }
                }
            }
        }
    }

    void updatePhysics(float dt)
    {
        float h = dt / SUB_STEPS;
        sf::FloatRect area = table.getPlayArea();

        for (int s = 0; s < SUB_STEPS; s++)
        {
            int i = 0;

            while (i < (int)balls.size())

                if (i == 0 && cueInPocket)
                {
                    i++;
                    continue;
                }

                balls[i].update(h);

                int pocketIndex = table.getPocketAt(balls[i].getPosition());

                if (pocketIndex >= 0)
                {
                    // Bola bernomor dihapus (indeks i kini bola berikutnya),
                    // bola putih tetap di vector (dilewati pada iterasi berikut)
                    pocketBall(i, pocketIndex);
                    continue;
                }

                balls[i].bounceInside(area);
                i++;
            }

            resolveCollisions();
        }
    }

    // -------------------------------------------------
    // M14: mengembalikan bola putih ke meja setelah foul
    // -------------------------------------------------
    // startIndex = 1 : abaikan bola putih; 0 : periksa semua bola
    bool spotIsFree(sf::Vector2f p, int startIndex = 1)
    {
        float minDist = 2.0f * BALL_RADIUS + 1.0f;

        for (int i = startIndex; i < balls.size(); i++)
        {
            if (vecLength(balls[i].getPosition() - p) < minDist)
            {
                return false;
            }
        }

        return true;
    }

    // Head spot jika kosong; jika tidak, titik kosong terdekat di sekitarnya
    sf::Vector2f findFreeSpotNear(sf::Vector2f head, int startIndex)
    {
        if (spotIsFree(head, startIndex))
        {
            return head;
        }

        sf::FloatRect a = table.getPlayArea();

        for (float ring = 30; ring < 600; ring += 30)
        {
            for (int k = 0; k < 24; k++)
            {
                float ang = 2 * PI * k / 24.0f;
                sf::Vector2f c(head.x + cos(ang) * ring, head.y + sin(ang) * ring);

                if (c.x < a.left + BALL_RADIUS || c.x > a.left + a.width - BALL_RADIUS ||
                    c.y < a.top + BALL_RADIUS  || c.y > a.top + a.height - BALL_RADIUS)
                {
                    continue;
                }

                if (table.getPocketAt(c) >= 0) continue;

                if (spotIsFree(c, startIndex)) return c;
            }
        }

        return head;
    }

    sf::Vector2f findFreeSpot()
    {
        return findFreeSpotNear(table.getHeadSpot(), 1);
    }

    // Mengembalikan bola bernomor ke meja (di foot spot / titik kosong terdekat)
    void respotBall(int number)
    {
        int idx = -1;

        for (int i = 0; i < pocketed.size(); i++)
        {
            if (pocketed[i].number == number) idx = i;
        }

        if (idx < 0) return;

        PocketedBall p = pocketed[idx];
        pocketed.erase(pocketed.begin() + idx);

        sf::Vector2f pos = findFreeSpotNear(sf::Vector2f(FOOT_SPOT_X, FOOT_SPOT_Y), 0);

        PoolBall b(BALL_RADIUS, pos, p.color, p.number, p.striped);

        if (font != NULL)
        {
            b.setFont(*font);
        }

        balls.push_back(b);
    }

    // Menerapkan hasil penilaian tembakan: foul, pesan, bola kembali ke meja
    void applyOutcome(ShotOutcome& out)
    {
        if (out.result != RESULT_PLAYING)
        {
            endReason = out.reason;
            if (out.foul) foulCount++;
            return;
        }

        if (out.foul)
        {
            foulCount++;
            showMessage("FOUL!  " + out.reason, true);

            for (int i = 0; i < out.respot.size(); i++)
            {
                respotBall(out.respot[i]);
            }
        }
        else if (out.kept.size() > 0)
        {
            if (rules.getCurrentTargetBall() == 8)
                showMessage("Sah!  Sisa bola 8 saja", false);
            else
                showMessage("Sah!  Lanjutkan, bidik bola mana saja", false);
        }
    }

    void respawnCueBall()
    {
        balls[0].setPosition(findFreeSpot());
        balls[0].setVelocity(sf::Vector2f(0, 0));
        cueInPocket = false;
    }

    // Memajukan animasi bola jatuh dan timer pesan
    void updateEffects(float dt)
    {
        for (int i = 0; i < falling.size(); )
        {
            falling[i].t += dt / POCKET_FALL_TIME;

            if (falling[i].t >= 1.0f)
            {
                falling.erase(falling.begin() + i);
            }
            else
            {
                i++;
            }
        }

        if (messageTimer > 0)
        {
            messageTimer -= dt;
        }
    }

    // -------------------------------------------------
    // Menghitung titik tumbukan pertama pada arah bidikan
    // (dinding atau bola lain) untuk garis bidik dan ghost ball
    // -------------------------------------------------
    void computeGuide()
    {
        sf::Vector2f p = balls[0].getPosition();
        sf::Vector2f d = cue.getDirection();
        float r = BALL_RADIUS;
        sf::FloatRect a = table.getPlayArea();

        float bestT = 100000.0f;
        int hitIndex = -1;
        float t;

        if (d.x > 0.0001f)
        {
            t = (a.left + a.width - r - p.x) / d.x;
            if (t < bestT) bestT = t;
        }
        else if (d.x < -0.0001f)
        {
            t = (a.left + r - p.x) / d.x;
            if (t < bestT) bestT = t;
        }

        if (d.y > 0.0001f)
        {
            t = (a.top + a.height - r - p.y) / d.y;
            if (t < bestT) bestT = t;
        }
        else if (d.y < -0.0001f)
        {
            t = (a.top + r - p.y) / d.y;
            if (t < bestT) bestT = t;
        }

        if (bestT < 0) bestT = 0;

        // Bola putih menyentuh bola lain saat jarak pusat = 2 * radius
        float lim = 4.0f * r * r;

        for (int i = 1; i < balls.size(); i++)
        {
            sf::Vector2f c = balls[i].getPosition() - p;
            float proj = c.x * d.x + c.y * d.y;

            if (proj <= 0) continue;

            float perp2 = c.x * c.x + c.y * c.y - proj * proj;

            if (perp2 >= lim) continue;

            t = proj - sqrt(lim - perp2);

            if (t >= 0 && t < bestT)
            {
                bestT = t;
                hitIndex = i;
            }
        }

        ghostPos = p + d * bestT;
        ghostHitsBall = (hitIndex >= 0);

        if (ghostHitsBall)
        {
            targetDir = vecNormalize(balls[hitIndex].getPosition() - ghostPos);
        }

        cue.setGuideLength(bestT);
    }

    // Menggambar ghost ball dan arah bola target
    void drawGhost(sf::RenderWindow& window)
    {
        float pulse = 150 + 60 * sin(clockTime * 5.0f);

        sf::CircleShape ghost(BALL_RADIUS);
        ghost.setOrigin(BALL_RADIUS, BALL_RADIUS);
        ghost.setPosition(ghostPos);
        ghost.setFillColor(sf::Color(255, 255, 255, 25));
        ghost.setOutlineThickness(1.5f);
        ghost.setOutlineColor(sf::Color(255, 255, 255, (sf::Uint8)pulse));
        window.draw(ghost);

        if (ghostHitsBall)
        {
            sf::Vector2f start = ghostPos + targetDir * (2.0f * BALL_RADIUS);
            sf::Vector2f end = start + targetDir * 70.0f;

            sf::VertexArray line(sf::Lines, 2);
            line[0] = sf::Vertex(start, sf::Color(255, 220, 90, 220));
            line[1] = sf::Vertex(end,   sf::Color(255, 220, 90, 0));
            window.draw(line);
        }
    }

    // M14: bola yang sedang jatuh ke lubang (mengecil dan memudar)
    void drawFalling(sf::RenderWindow& window)
    {
        for (int i = 0; i < falling.size(); i++)
        {
            PocketAnim& a = falling[i];
            float k = a.t;

            sf::Color c = mixColor(a.color, sf::Color(0, 0, 0), k * 0.75f);
            c.a = (sf::Uint8)(255 * (1.0f - k * k));

            float rad = BALL_RADIUS * (1.0f - 0.55f * k);

            sf::CircleShape b(rad);
            b.setOrigin(rad, rad);
            b.setPosition(a.from + (a.to - a.from) * k);
            b.setFillColor(c);
            window.draw(b);
        }
    }

    // M14: panel bola yang sudah masuk lubang (15 slot)
    void drawPocketedTray(sf::RenderWindow& window)
    {
        sf::RectangleShape panel(sf::Vector2f(410, 40));
        panel.setPosition(250, 14);
        panel.setFillColor(sf::Color(0, 0, 0, 110));
        panel.setOutlineThickness(1);
        panel.setOutlineColor(sf::Color(255, 255, 255, 40));
        window.draw(panel);

        drawText(window, font, "MASUK", 12, 260, 28,
                 sf::Color(255, 255, 255, 200), false, true);

        for (int i = 0; i < OBJECT_BALLS; i++)
        {
            sf::Vector2f c(325.0f + i * 22.0f, 34.0f);

            sf::CircleShape slot(9);
            slot.setOrigin(9, 9);
            slot.setPosition(c);

            if (i < pocketed.size())
            {
                PocketedBall& p = pocketed[i];

                if (p.striped)
                {
                    // Bola strip: putih dengan cincin warna
                    slot.setRadius(7);
                    slot.setOrigin(7, 7);
                    slot.setFillColor(sf::Color(245, 245, 235));
                    slot.setOutlineThickness(2);
                    slot.setOutlineColor(p.color);
                }
                else
                {
                    slot.setFillColor(p.color);
                }

                window.draw(slot);

                int lum = (p.color.r + p.color.g + p.color.b) / 3;
                sf::Color txt = (p.striped || lum > 140) ? sf::Color(20, 20, 20)
                                                         : sf::Color(255, 255, 255);

                drawText(window, font, intToString(p.number), 10,
                         c.x, c.y, txt, true, true);
            }
            else
            {
                slot.setFillColor(sf::Color(255, 255, 255, 18));
                slot.setOutlineThickness(1);
                slot.setOutlineColor(sf::Color(255, 255, 255, 50));
                window.draw(slot);
            }
        }
    }

    // M14: notifikasi singkat di atas meja
    void drawMessage(sf::RenderWindow& window)
    {
        if (messageTimer <= 0) return;

        float a = messageTimer < 0.6f ? messageTimer / 0.6f : 1.0f;

        sf::RectangleShape box(sf::Vector2f(480, 34));
        box.setOrigin(240, 17);
        box.setPosition(550, 160);

        if (messageIsFoul) box.setFillColor(sf::Color(150, 30, 30, (sf::Uint8)(215 * a)));
        else               box.setFillColor(sf::Color(0, 0, 0, (sf::Uint8)(175 * a)));

        box.setOutlineThickness(1.5f);
        box.setOutlineColor(sf::Color(250, 205, 60, (sf::Uint8)(200 * a)));
        window.draw(box);

        drawText(window, font, message, 18, 550, 160,
                 sf::Color(255, 255, 255, (sf::Uint8)(255 * a)), true, true);
    }

    // M14: layar selesai saat semua bola bernomor masuk
    void drawFinished(sf::RenderWindow& window)
    {
        sf::RectangleShape veil(sf::Vector2f(900, 500));
        veil.setPosition(100, 100);
        veil.setFillColor(sf::Color(0, 0, 0, 160));
        window.draw(veil);

        bool won = (rules.getResult() == RESULT_WON);

        // Panel di belakang teks agar tetap terbaca di atas bola
        sf::RectangleShape box(sf::Vector2f(620, 220));
        box.setOrigin(310, 110);
        box.setPosition(550, 345);
        box.setFillColor(sf::Color(0, 0, 0, 170));
        box.setOutlineThickness(2);
        box.setOutlineColor(won ? sf::Color(250, 205, 60, 220) : sf::Color(235, 80, 70, 220));
        window.draw(box);

        drawText(window, font, won ? "ANDA MENANG!" : "GAME OVER", 48, 550, 270,
                 won ? sf::Color(250, 205, 60) : sf::Color(235, 80, 70), true, true);

        drawText(window, font, endReason, 22, 550, 328,
                 sf::Color(255, 255, 255), true);

        drawText(window, font,
                 "Tembakan: " + intToString(shotCount) + "   |   Foul: " +
                 intToString(foulCount),
                 22, 550, 368, sf::Color(255, 255, 255, 210), true);

        drawText(window, font, "Tekan R untuk main lagi   |   Esc untuk kembali ke lobby",
                 18, 550, 418, sf::Color(255, 255, 255, 190), true);
    }

    // -------------------------------------------------
    // Panel kekuatan pukulan (bawah kiri)
    // -------------------------------------------------
    void drawPowerBar(sf::RenderWindow& window)
    {
        sf::RectangleShape panel(sf::Vector2f(480, 52));
        panel.setPosition(80, 658);
        panel.setFillColor(sf::Color(0, 0, 0, 110));
        panel.setOutlineThickness(1);
        panel.setOutlineColor(sf::Color(255, 255, 255, 40));
        window.draw(panel);

        float fraction = cue.getEnergy() / cue.getMaxEnergy();
        const int cells = 25;

        drawText(window, font, "KEKUATAN", 15, 96, 673,
                 sf::Color(255, 255, 255, 200), false, true);

        for (int i = 0; i < cells; i++)
        {
            sf::RectangleShape cell(sf::Vector2f(10, 26));
            cell.setPosition(192 + i * 12.0f, 671);

            if (i < fraction * cells)
            {
                cell.setFillColor(mixColor(sf::Color(60, 205, 95),
                                           sf::Color(235, 50, 40),
                                           i / (cells - 1.0f)));
            }
            else
            {
                cell.setFillColor(sf::Color(255, 255, 255, 28));
            }

            window.draw(cell);
        }

        drawText(window, font, intToString((int)(fraction * 100)) + "%",
                 18, 504, 672, sf::Color(255, 255, 255), false, true);
    }

    // -------------------------------------------------
    // Panel analisis pergerakan bola putih (dari M12)
    // -------------------------------------------------
    void drawInfo(sf::RenderWindow& window)
    {
        if (!showInfo) return;

        string status;
        if (state == AIMING)        status = "Membidik";
        else if (state == CHARGING) status = "Mengisi kekuatan";
        else if (state == STRIKING) status = "Memukul";
        else if (state == FINISHED) status = "Selesai";
        else                        status = "Bola bergerak";

        sf::Vector2f v = balls[0].getVelocity();

        sf::RectangleShape panel(sf::Vector2f(450, 52));
        panel.setPosition(570, 658);
        panel.setFillColor(sf::Color(0, 0, 0, 110));
        panel.setOutlineThickness(1);
        panel.setOutlineColor(sf::Color(255, 255, 255, 40));
        window.draw(panel);

        // Dua kolom agar muat di panel
        stringstream left, right;
        left  << "Status : " << status << "\n"
              << "Kekuatan : " << (int)cue.getEnergy() << " / "
              << (int)cue.getMaxEnergy();
        right << "Kecepatan : " << (int)vecLength(v) << " px/dtk\n"
              << "Posisi : (" << (int)balls[0].getPosition().x << ", "
              << (int)balls[0].getPosition().y << ")";

        drawText(window, font, left.str(),  13, 582, 664,
                 sf::Color(230, 230, 230), false);
        drawText(window, font, right.str(), 13, 800, 664,
                 sf::Color(230, 230, 230), false);
    }

    // Indikator bola target saat ini (kanan panel "MASUK")
    void drawTarget(sf::RenderWindow& window)
    {
        int target = rules.getCurrentTargetBall();

        sf::RectangleShape panel(sf::Vector2f(104, 40));
        panel.setPosition(676, 14);
        panel.setFillColor(sf::Color(0, 0, 0, 110));
        panel.setOutlineThickness(1);
        panel.setOutlineColor(sf::Color(255, 255, 255, 40));
        window.draw(panel);

        drawText(window, font, "TARGET", 12, 686, 28,
                 sf::Color(255, 255, 255, 200), false, true);

        if (target == 0)
        {
            drawText(window, font, "BEBAS", 13, 740, 28,
                     sf::Color(255, 220, 90), false, true);
            return;
        }

        if (target < 0) return;

        sf::Color col(150, 150, 150);
        bool striped = (target >= 9);
        bool found = false;

        for (int i = 0; i < balls.size(); i++)
        {
            if (balls[i].getNumber() == target)
            {
                col = balls[i].getColor();
                found = true;
            }
        }

        // Bola target yang baru saja masuk (belum dinilai) sudah tidak ada
        // di daftar bola, ambil warnanya dari daftar bola yang masuk
        for (int i = 0; i < pocketed.size() && !found; i++)
        {
            if (pocketed[i].number == target)
            {
                col = pocketed[i].color;
                found = true;
            }
        }

        sf::Vector2f c(752.0f, 34.0f);
        sf::CircleShape dot(11);
        dot.setOrigin(11, 11);
        dot.setPosition(c);

        if (striped)
        {
            dot.setFillColor(sf::Color(245, 245, 235));
            dot.setOutlineThickness(3);
            dot.setOutlineColor(col);
        }
        else
        {
            dot.setFillColor(col);
            dot.setOutlineThickness(1);
            dot.setOutlineColor(sf::Color(255, 255, 255, 120));
        }

        window.draw(dot);

        int lum = (col.r + col.g + col.b) / 3;
        sf::Color txt = (striped || lum > 140) ? sf::Color(20, 20, 20) : sf::Color(255, 255, 255);

        drawText(window, font, intToString(target), 12, c.x, c.y, txt, true, true);
    }

    // Menggambar HUD
    void drawHUD(sf::RenderWindow& window)
    {
        drawText(window, font, "Tembakan: " + intToString(shotCount),
                 20, 80, 12, sf::Color(255, 255, 255), false, true);

        drawText(window, font, "Foul: " + intToString(foulCount),
                 14, 80, 38, sf::Color(255, 190, 170, 220), false);

        drawPocketedTray(window);
        drawTarget(window);

        drawText(window, font, "Esc: Lobby   R: Ulang   Tab: Info",
                 15, 910, 30, sf::Color(255, 255, 255, 170), true);

        drawPowerBar(window);
        drawInfo(window);

        string status = "";

        if (state == AIMING)
            status = "Bidik dengan mouse, lalu TAHAN klik kiri untuk mengisi kekuatan";
        else if (state == CHARGING)
            status = "Lepas klik kiri untuk memukul  |  Klik kanan untuk batal";
        else if (state == ROLLING)
            status = "Bola sedang bergerak...";
        else if (state == FINISHED)
            status = "Permainan selesai  |  R : main lagi";

        drawText(window, font, status, 16, WINDOW_W / 2.0f, 732,
                 sf::Color(255, 255, 255, 190), true);
    }

public:
    GameController()
    {
        font = NULL;
        state = AIMING;
        shotVelocity = sf::Vector2f(0, 0);
        shotCount = 0;
        showInfo = true;
        clockTime = 0;

        ghostPos = sf::Vector2f(0, 0);
        ghostHitsBall = false;
        targetDir = sf::Vector2f(1, 0);

        cueInPocket = false;
        foulCount = 0;
        messageTimer = 0;
        messageIsFoul = false;
    }

    // Menyiapkan permainan (dipanggil sekali setelah font dimuat)
    void initialize(sf::Font* f)
    {
        font = f;
        resetBalls();
    }

    // Menyusun ulang semua bola (bola putih + 15 bola)
    void resetBalls()
    {
        balls.clear();

        // M14: bersihkan status lubang
        pocketed.clear();
        falling.clear();
        cueInPocket = false;
        foulCount = 0;
        messageTimer = 0;

        rules.reset();
        endReason = "";

        // Bola putih di head spot (300, 350), paling depan (indeks 0)
        balls.push_back(PoolBall(BALL_RADIUS, table.getHeadSpot(),
                                 sf::Color(255, 255, 255), 0, false));

        // 15 bola bernomor dalam susunan segitiga
        vector<PoolBall> rack = createBalls(BALL_RADIUS, font);

        for (int i = 0; i < rack.size(); i++)
        {
            balls.push_back(rack[i]);
        }

        cue.setEnergy(0);
        shotVelocity = sf::Vector2f(0, 0);
        shotCount = 0;
        state = AIMING;

        cue.setPosition(balls[0].getPosition());
        computeGuide();
    }

    // Memperbarui seluruh permainan untuk satu frame
    void update(float dt, PlayerInput& input)
    {
        clockTime += dt;
        updateEffects(dt);

        if (input.wasResetPressed())
        {
            resetBalls();
            return;
        }

        if (input.wasInfoPressed())
        {
            showInfo = !showInfo;
        }

        // ---- Input: perubahan status ----
        if (input.wasLeftPressed() && state == AIMING)
        {
            cue.setEnergy(0);
            state = CHARGING;
        }

        if (state == CHARGING)
        {
            if (input.wasCancelPressed())
            {
                cue.setEnergy(0);
                state = AIMING;
            }
            else if (input.wasLeftReleased() || !input.isLeftDown())
            {
                if (cue.getEnergy() < MIN_ENERGY)
                {
                    cue.setEnergy(0);
                    state = AIMING;
                }
                else
                {
                    // Simpan kecepatan, lalu tongkat menyodok maju
                    shotVelocity = cue.getShotVelocity();
                    state = STRIKING;
                }
            }
        }

        // ---- Update per status ----
        cue.setPosition(balls[0].getPosition());

        if (state == AIMING || state == CHARGING)
        {
            cue.setDirection(input.getMousePosition());
            computeGuide();
        }

        if (state == CHARGING)
        {
            cue.setEnergy(cue.getEnergy() + CHARGE_SPEED * dt);
        }
        else if (state == STRIKING)
        {
            // Tongkat bergerak maju; saat menyentuh bola, bola dipukul
            cue.setEnergy(cue.getEnergy() - STRIKE_SPEED * dt);

            if (cue.getEnergy() <= 0)
            {
                fireShot();
            }
        }

        // Fisika bola berjalan terus
        updatePhysics(dt);

        // Semua bola berhenti: akhiri giliran
        if (state == ROLLING && !anyBallMoving(balls))
        {
            // Nilai tembakan berdasarkan aturan Rotation
            ShotOutcome outcome = rules.evaluateShot();

            // Scratch: bola putih dikembalikan ke meja
            if (cueInPocket)
            {
                respawnCueBall();
            }

            applyOutcome(outcome);

            if (rules.getResult() != RESULT_PLAYING)
            {
                state = FINISHED;       // menang atau kalah
                cue.setEnergy(0);
            }
            else
            {
                state = AIMING;
                cue.setPosition(balls[0].getPosition());
                computeGuide();
            }
        }
    }

    // Menggambar meja, bola, tongkat, dan HUD
    void draw(sf::RenderWindow& window)
    {
        table.draw(window);

        bool showCue = (state != ROLLING && state != FINISHED);

        if (showCue)
        {
            drawGhost(window);
        }

        for (int i = 0; i < balls.size(); i++)
        {
            // Bola putih yang sedang di lubang tidak digambar
            if (i == 0 && cueInPocket) continue;

            balls[i].draw(window);
        }

        drawFalling(window);

        if (showCue)
        {
            cue.draw(window);
        }

        drawMessage(window);

        if (state == FINISHED)
        {
            drawFinished(window);
        }

        drawHUD(window);
    }

    int getShotCount()      { return shotCount; }
    int getPocketedCount()  { return (int)pocketed.size(); }
    int getFoulCount()      { return foulCount; }
    int getCurrentTargetBall() { return rules.getCurrentTargetBall(); }
    GameResult getResult()  { return rules.getResult(); }
};
