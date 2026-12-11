#pragma once

#include <vector>
#include <string>
#include <sstream>

using namespace std;

// Status akhir permainan
enum GameResult
{
    RESULT_PLAYING,   // permainan masih berjalan
    RESULT_WON,       // menang
    RESULT_LOST       // kalah (game over)
};

// Hasil penilaian satu tembakan (dikembalikan oleh evaluateShot)
struct ShotOutcome
{
    bool foul;              // tembakan foul?
    bool earlyWin;          // menang lewat bola 8 saat bola lain masih ada
    GameResult result;      // status permainan setelah tembakan ini
    string reason;          // alasan foul / kemenangan / kekalahan
    vector<int> kept;       // bola yang masuk dan tetap dihitung (tembakan sah)
    vector<int> respot;     // bola yang harus dikembalikan ke meja (foul)

    ShotOutcome()
    {
        foul = false;
        earlyWin = false;
        result = RESULT_PLAYING;
    }
};

class RotationRules
{
private:
    bool onTable[16];               // onTable[n] = bola n masih di meja (1-15)
    bool shotActive;
    bool eightOnlyAtShot;           // saat tembakan dimulai hanya bola 8 yang tersisa
    int firstContact;               // bola pertama yang disentuh (-1 = belum ada)
    bool contactFoulReported;       // foul sentuhan sudah dilaporkan (cukup sekali)
    bool cueScratch;
    vector<int> pocketedThisShot;
    GameResult result;

    static string numStr(int n)
    {
        stringstream ss;
        ss << n;
        return ss.str();
    }

    static bool contains(const vector<int>& v, int n)
    {
        for (int i = 0; i < (int)v.size(); i++)
        {
            if (v[i] == n) return true;
        }

        return false;
    }

    // Jumlah bola selain 8 yang masih di meja setelah tembakan ini
    int othersLeftAfterShot()
    {
        int count = 0;

        for (int n = 1; n <= 15; n++)
        {
            if (n == 8) continue;

            if (onTable[n] && !contains(pocketedThisShot, n))
            {
                count++;
            }
        }

        return count;
    }

public:
    RotationRules()
    {
        reset();
    }

    // Mulai permainan baru: 15 bola di meja
    void reset()
    {
        for (int n = 0; n < 16; n++)
        {
            onTable[n] = (n >= 1);
        }

        shotActive = false;
        eightOnlyAtShot = false;
        firstContact = -1;
        contactFoulReported = false;
        cueScratch = false;
        pocketedThisShot.clear();
        result = RESULT_PLAYING;
    }

    int getCurrentTargetBall()
    {
        bool others = false;

        for (int n = 1; n <= 15; n++)
        {
            if (n != 8 && onTable[n]) others = true;
        }

        if (others) return 0;
        if (onTable[8]) return 8;

        return -1;
    }

    bool isFreeTarget()   { return getCurrentTargetBall() == 0; }
    bool isEightTurn()    { return getCurrentTargetBall() == 8; }

    // Jumlah bola selain 8 yang masih di meja
    int countOthersOnTable()
    {
        int c = 0;
        for (int n = 1; n <= 15; n++) if (n != 8 && onTable[n]) c++;
        return c;
    }

    GameResult getResult()        { return result; }
    bool isOnTable(int n)         { return n >= 1 && n <= 15 && onTable[n]; }

    // ---- Pencatatan kejadian selama tembakan ----

    void beginShot()
    {
        if (result != RESULT_PLAYING) return;

        shotActive = true;
        eightOnlyAtShot = (getCurrentTargetBall() == 8);
        firstContact = -1;
        contactFoulReported = false;
        cueScratch = false;
        pocketedThisShot.clear();
    }

    string registerCueContact(int ballNumber)
    {
        if (!shotActive) return "";
        if (ballNumber < 1 || ballNumber > 15) return "";

        bool isFirst = (firstContact < 0);

        if (isFirst)
        {
            firstContact = ballNumber;
        }

        if (!isFirst || contactFoulReported) return "";

        string reason = "";

        if (eightOnlyAtShot)
        {
            if (ballNumber != 8) reason = "Sentuhan pertama harus bola 8";
        }
        else if (ballNumber == 8)
        {
            reason = "Bola 8 disentuh sebelum waktunya";
        }

        if (reason != "") contactFoulReported = true;

        return reason;
    }

    void registerPocketed(int ballNumber)
    {
        if (!shotActive) return;
        if (ballNumber < 1 || ballNumber > 15) return;

        if (!contains(pocketedThisShot, ballNumber))
        {
            pocketedThisShot.push_back(ballNumber);
        }
    }

    void registerScratch()
    {
        if (shotActive) cueScratch = true;
    }

    // ---- Penilaian tembakan (dipanggil saat semua bola berhenti) ----
    ShotOutcome evaluateShot()
    {
        ShotOutcome out;
        out.result = result;

        if (!shotActive) return out;
        shotActive = false;

        // 1. Foul?
        if (cueScratch)
        {
            out.foul = true;
            out.reason = "Bola putih masuk lubang";
        }
        else if (firstContact < 0)
        {
            out.foul = true;
            out.reason = "Bola putih tidak menyentuh bola apa pun";
        }
        else if (eightOnlyAtShot && firstContact != 8)
        {
            out.foul = true;
            out.reason = "Sentuhan pertama harus bola 8";
        }
        else if (!eightOnlyAtShot && firstContact == 8)
        {
            out.foul = true;
            out.reason = "Bola 8 disentuh sebelum waktunya";
        }

        bool eightPocketed = contains(pocketedThisShot, 8);

        // 2. Bola 8 masuk: menang hanya bila tembakan sah DAN semua bola
        //    lain sudah habis; selain itu kalah
        if (eightPocketed)
        {
            if (out.foul)
            {
                out.result = RESULT_LOST;
                out.reason = "Bola 8 masuk saat foul (" + out.reason + ")";
            }
            else
            {
                out.result = RESULT_WON;

                if (othersLeftAfterShot() > 0)
                {
                    out.earlyWin = true;
                    out.reason = "Bola 8 masuk lewat pantulan sah (Early Win)";
                }
                else
                {
                    out.earlyWin = false;
                    out.reason = "Semua bola habis, bola 8 masuk dengan sah";
                }

                // Bola lain yang ikut masuk tetap dihitung
                for (int i = 0; i < (int)pocketedThisShot.size(); i++)
                {
                    out.kept.push_back(pocketedThisShot[i]);
                }
            }

            // Permainan selesai: tidak ada bola yang dikembalikan
            for (int i = 0; i < (int)pocketedThisShot.size(); i++)
            {
                onTable[pocketedThisShot[i]] = false;
            }

            result = out.result;
            return out;
        }

        // 3. Tanpa bola 8
        if (out.foul)
        {
            // Bola yang masuk dikembalikan ke meja (onTable tidak berubah)
            out.respot = pocketedThisShot;
        }
        else
        {
            // Tembakan sah: semua bola yang masuk tetap masuk
            for (int i = 0; i < (int)pocketedThisShot.size(); i++)
            {
                onTable[pocketedThisShot[i]] = false;
                out.kept.push_back(pocketedThisShot[i]);
            }
        }

        out.result = RESULT_PLAYING;
        return out;
    }
};
