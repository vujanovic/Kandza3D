#pragma once
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif
#include <glm/gtx/intersect.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "shader.hpp"

// ai koriscen da prevede i formatira komentare jer sam pola pisao na engleskom pola na srpskom


// koliko daleko duz dir zrak prvi put pogadja neki trougao (1 = u start + dir), ogroman broj ako promasi
inline float firstHit(const std::vector<glm::vec3>& triangles, const glm::vec3& start, const glm::vec3& dir)
{
    float nearest = 1e9f;
    for (size_t i = 0; i + 2 < triangles.size(); i += 3)
    {
        glm::vec2 where; float t = -1.0f;
        if (glm::intersectRayTriangle(start, dir, triangles[i], triangles[i + 1], triangles[i + 2], where, t) && t >= 0.0f)
            nearest = glm::min(nearest, t);
    }
    return nearest;
}

class ObjPart
{
public:
    void load(const std::string& folder, const std::string& objName, const std::string& textureName)
    {
        std::ifstream file(folder + "/" + objName);
        if (!file) { std::cout << "Cannot open " << folder << "/" << objName << std::endl; return; }

        std::vector<glm::vec3> pos, nor;
        std::vector<glm::vec2> tex;
        std::vector<float> data;                 // pozicija, normala, uv
        std::string line, word;
        while (std::getline(file, line))
        {
            std::istringstream s(line);
            s >> word;
            if (word == "v")       { glm::vec3 v; s >> v.x >> v.y >> v.z; pos.push_back(v); }
            else if (word == "vn") { glm::vec3 v; s >> v.x >> v.y >> v.z; nor.push_back(v); }
            else if (word == "vt") { glm::vec2 v; s >> v.x >> v.y;        tex.push_back(v); }
            else if (word == "f")
            {
                while (s >> word)
                {
                    int p = 0, t = 0, n = 0;       // "pozicija/uv/normala"
                    char slash;
                    std::istringstream corner(word);
                    if (!(corner >> p >> slash >> t >> slash >> n)) continue;
                    glm::vec3 P = pos[p - 1], N = nor[n - 1];
                    glm::vec2 T = tex[t - 1];
                    corners.push_back(P);
                    data.insert(data.end(), { P.x, P.y, P.z, N.x, N.y, N.z, T.x, T.y });
                }
            }
            word.clear();
        }
        upload(data);

        int w, h, channels;
        stbi_set_flip_vertically_on_load(true);
        unsigned char* pixels = stbi_load((folder + "/" + textureName).c_str(), &w, &h, &channels, 3);
        stbi_set_flip_vertically_on_load(false);   // globalno podesavanje: da ne utice na teksture koje se ucitavaju kasnije
        if (!pixels) { std::cout << "Cannot open " << folder << "/" << textureName << std::endl; return; }
        setTexture(w, h, pixels);
        stbi_image_free(pixels);
    }

    // sfera poluprecnika 1 oko koordinatnog pocetka, u jednoj boji
    void makeSphere(unsigned char r, unsigned char g, unsigned char b)
    {
        const int rings = 24, sectors = 48;
        std::vector<float> data;
        auto add = [&](int ring, int sector)
        {
            float a = glm::pi<float>() * ring / rings, s = 2.0f * glm::pi<float>() * sector / sectors;
            glm::vec3 p(std::sin(a) * std::sin(s), std::cos(a), std::sin(a) * std::cos(s));
            data.insert(data.end(), { p.x, p.y, p.z, p.x, p.y, p.z, 0.0f, 0.0f });
        };
        for (int i = 0; i < rings; i++)
            for (int j = 0; j < sectors; j++)
            {
                add(i, j); add(i + 1, j); add(i + 1, j + 1);
                add(i, j); add(i + 1, j + 1); add(i, j + 1);
            }
        upload(data);
        unsigned char pixel[3] = { r, g, b };
        setTexture(1, 1, pixel);
    }

    const std::vector<glm::vec3>& triangles() const { return corners; }

    void draw() const
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, count);
        glBindVertexArray(0);
    }

private:
    GLuint vao = 0, vbo = 0, texture = 0;
    GLsizei count = 0;
    std::vector<glm::vec3> corners; // tri po trouglu, samo za ucitane fajlove

    void upload(const std::vector<float>& data)
    {
        count = (GLsizei)(data.size() / 8);
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
        const GLsizei stride = 8 * sizeof(float);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
        for (int i = 0; i < 3; i++) glEnableVertexAttribArray(i);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void setTexture(int w, int h, const unsigned char* pixels)
    {
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
};

struct Toy
{
    enum State { Resting, Held, Falling, InPit, Collected };

    std::vector<glm::vec3> triangles;        // tri temena po trouglu, u prostoru modela
    glm::mat4 shape = glm::mat4(1.0f);       // rotacija i skaliranje
    glm::vec3 lo, hi;                        // granice kvadra oko pos, u prostoru masine
    glm::vec3 pos = glm::vec3(0.0f);         // u prostoru masine
    State state = Resting;

    // dok pada: odakle, dokle, kojom brzinom
    glm::vec3 from = glm::vec3(0.0f), to = glm::vec3(0.0f);
    float speed = 0.0f;
    bool toPit = false;

    glm::mat4 matrix() const { return glm::translate(glm::mat4(1.0f), pos) * shape; }

    // da li duz od a do b (u prostoru masine) sece povrsinu igracke?
    bool crossedBy(const glm::vec3& a, const glm::vec3& b) const
    {
        // prvo brza provera: da li je duz uopste blizu kvadra oko igracke?
        if (glm::any(glm::lessThan(glm::max(a, b), pos + lo)) ||
            glm::any(glm::greaterThan(glm::min(a, b), pos + hi))) return false;

        return hitBy(a, b - a) <= 1.0f;
    }

    // iste jedinice kao firstHit(), ali je zrak u prostoru masine
    float hitBy(const glm::vec3& start, const glm::vec3& dir) const
    {
        glm::mat4 inv = glm::inverse(matrix());            // u prostor modela
        return firstHit(triangles, glm::vec3(inv * glm::vec4(start, 1)), glm::vec3(inv * glm::vec4(dir, 0)));
    }
};

class ClawMachine
{
public:
    // podesavanja koja mozda treba menjati
    glm::mat4 base = glm::mat4(1.0f);                     // postavlja / skalira celu masinu
    glm::vec3 lightPos = glm::vec3(8.0f, 25.0f, 20.0f);   // u prostoru sveta
    float moveSpeed = 3.0f, dropSpeed = 4.0f, gripSpeed = 1.5f;
    glm::vec3 slotPos = glm::vec3(3.1f, 4.5f, 5.0f);      // otvor za zeton, na prednjoj ploci

    bool showFloor = true;                                // drveni pod oko masine

    // trenutni polozaj kandze, pos je mesto gde se sajla spaja sa kandzom (u prostoru masine)
    glm::vec3 pos = glm::vec3(0.0f, topY, 0.0f);
    float grip = 0.0f;                                    // 0 = otvorena, 1 = zatvorena

    std::vector<Toy> toys;                                // dodaju se sa addToy()
    float gravity = 25.0f;

    // stavlja igracku na dno masine u tacku (x, z), u prostoru masine. triangles: tri temena po trouglu,
    // u prostoru modela. vraca indeks igracke za toyMatrix()
    int addToy(const std::vector<glm::vec3>& triangles, float x, float z, float angleDegrees, float scale)
    {
        Toy toy;
        toy.triangles = triangles;
        toy.shape = glm::scale(glm::rotate(glm::mat4(1.0f), glm::radians(angleDegrees), glm::vec3(0, 1, 0)), glm::vec3(scale));
        toy.lo = glm::vec3(1e9f); toy.hi = glm::vec3(-1e9f);
        for (const glm::vec3& v : triangles)
        {
            glm::vec3 p = glm::vec3(toy.shape * glm::vec4(v, 1));
            toy.lo = glm::min(toy.lo, p); toy.hi = glm::max(toy.hi, p);
        }
        toy.pos = glm::vec3(x, prizeFloorY - toy.lo.y, z);
        toys.push_back(toy);
        return (int)toys.size() - 1;
    }

    // matrica modela (u prostor sveta) za crtanje igracke
    glm::mat4 toyMatrix(int i) const { return base * toys[i].matrix(); }
    bool toyVisible(int i) const { return toys[i].state != Toy::Collected; }

    // ---- jedna runda: zeton -> igra -> igracka padne u rupu -> uzimanje igracke -> gasenje ----
    void insertToken() { if (phase == Off) phase = Playing; }

    // igrac je kliknuo duz ovog zraka u prostoru sveta (sa nisanom: pozicija kamere i pravac pogleda)
    void click(const glm::vec3& worldFrom, const glm::vec3& worldDir)
    {
        if (rayOnSlot(worldFrom, worldDir)) insertToken();
        if (phase != Won) return;

        glm::mat4 inv = glm::inverse(base);                // u prostor masine
        glm::vec3 from = glm::vec3(inv * glm::vec4(worldFrom, 1)), dir = glm::vec3(inv * glm::vec4(worldDir, 0));
        float wall = firstHit(cabinet.triangles(), from, dir);
        for (Toy& toy : toys)
            if (toy.state == Toy::InPit && toy.hitBy(from, dir) < wall)   // ne moze kroz kuciste
            {
                toy.state = Toy::Collected;
                phase = Off;
            }
    }

    // ---- lampa na krovu: ugaseno = tamna, igra = plava, pobeda = naizmenicno zelena i crvena ----
    float blinkTime = 0.5f;                                // sekundi po boji
    glm::vec3 lampColor() const
    {
        if (phase == Off) return glm::vec3(0.0f);
        if (phase == Playing) return glm::vec3(0.1f, 0.3f, 1.0f);
        return (int)(wonTime / blinkTime) % 2 == 0 ? glm::vec3(0.1f, 1.0f, 0.2f) : glm::vec3(1.0f, 0.1f, 0.1f);
    }
    glm::vec3 lampPosition() const { return glm::vec3(base * glm::vec4(lampPos, 1)); }       // u prostoru sveta
    float lampRange() const { return 14.0f * glm::length(glm::vec3(base[0])); }              // na ovoj udaljenosti je upola slabija

    void load(const std::string& folder)
    {
        program = Shader((folder + "/claw_machine.vert").c_str(), (folder + "/claw_machine.frag").c_str()).ID;
        cabinet.load(folder, "cabinet.obj", "palette.png");
        floor.load(folder, "floor.obj", "floor.png");
        glass.load(folder, "glass.obj", "palette.png");
        slot.load(folder, "token_slot.obj", "palette.png");
        rail.load(folder, "claw_rail.obj", "palette.png");
        trolley.load(folder, "claw_trolley.obj", "palette.png");
        lamp.makeSphere(45, 45, 55);
        cable.load(folder, "claw_cable.obj", "palette.png");
        body.load(folder, "claw_body.obj", "palette.png");
        for (int i = 0; i < 3; i++)
            finger[i].load(folder, "claw_finger_" + std::to_string(i + 1) + ".obj", "palette.png");
    }

    // ---- kretanje: pozivati u svakom frejmu dok kandza treba da se krece ----
    void moveX(float dir, float dt) { slide(glm::vec3(dir * moveSpeed * dt, 0, 0)); }  // -1 levo, +1 desno
    void moveZ(float dir, float dt) { slide(glm::vec3(0, 0, dir * moveSpeed * dt)); }  // -1 nazad, +1 napred
    bool goUp(float dt)   { pos.y = glm::min(topY, pos.y + dropSpeed * dt);           return pos.y >= topY; }
    bool goDown(float dt) { pos.y = glm::max(lowestY(pos), pos.y - dropSpeed * dt);   return pos.y <= lowestY(pos); }
    bool open(float dt)   { grip = glm::max(0.0f, grip - gripSpeed * dt);             return grip <= 0.0f; }
    bool close(float dt)  { grip = glm::min(1.0f, grip + gripSpeed * dt);             return grip >= 1.0f; }

    // ---- hvatanje ----
    // spusta se dok ne obuhvati igracku ili ne udari u nesto. ako ima igracke: zatvori se, digne i igrac je nosi
    // ako nema igracke: odmah nazad gore, otvorena. release() otvara kandzu i igracka pada
    void startGrab() { if (state == Idle && held < 0) state = Down; }
    void release()   { if (state == Idle && held >= 0) { drop(toys[held]); held = -1; openedNow = true; state = Opening; } }
    bool busy() const { return state != Idle; }
    int  heldToy() const { return held; }           // indeks u toys, -1 = nista
    bool justClosed() const { return closedNow; }   // true samo u jednom frejmu: igracka je uhvacena
    bool justOpened() const { return openedNow; }   // true samo u jednom frejmu: igracka je pustena

    // pozvati jednom po frejmu. tasteri rade tek posle insertToken(), dok se igracka ne pusti u rupu
    void update(GLFWwindow* window, float dt)
    {
        dt = glm::min(dt, 0.05f);
        closedNow = openedNow = false;
        auto key = [&](int k) { return glfwGetKey(window, k) == GLFW_PRESS; };
        bool space = key(GLFW_KEY_SPACE), spacePressed = space && !spaceWasDown;   // drzanje tastera se racuna jednom
        spaceWasDown = space;

        switch (state)
        {
        case Idle:
            if (phase != Playing || toyFallingToPit()) break;
            if (key(GLFW_KEY_A)) moveX(-1, dt);
            if (key(GLFW_KEY_D)) moveX(+1, dt);
            if (key(GLFW_KEY_W)) moveZ(-1, dt);
            if (key(GLFW_KEY_S)) moveZ(+1, dt);
            if (spacePressed) { if (held >= 0) release(); else startGrab(); }
            break;
        case Down:
        {
            bool bottom = goDown(dt);
            target = toyUnderClaw(bottom);
            if (target >= 0) { state = Closing; pushed = 0; }
            else if (bottom || fingersTouchAnyToy()) state = Up;     // udarila u pod ili vrhom prsta u igracku
            break;
        }
        case Closing: closeAround(toys[target], dt); break;
        case Up:
        {
            bool top = goUp(dt), ready = held >= 0 || open(dt);
            if (top && ready) state = Idle;
            break;
        }
        case Opening: if (open(dt)) state = Idle; break;
        }

        for (Toy& toy : toys)
        {
            if (toy.state == Toy::Held) toy.pos = pos + holdOffset;
            if (toy.state == Toy::Falling)
            {
                fall(toy, dt);
                if (toy.state == Toy::InPit) { phase = Won; wonTime = -dt; }
            }
        }
        if (phase == Won) wonTime += dt;
    }

    // pozicija izmedju vrhova prstiju u prostoru sveta: ovde ide igracka koja se nosi
    glm::vec3 grabPoint() const { return glm::vec3(base * glm::vec4(pos + glm::vec3(0, -2.6f, 0), 1)); }

    // true ako je mis iznad otvora za zeton. viewProj = projection * view
    bool mouseOnSlot(GLFWwindow* window, const glm::mat4& viewProj) const
    {
        double mx, my; int w, h;
        glfwGetCursorPos(window, &mx, &my);
        glfwGetWindowSize(window, &w, &h);
        if (w == 0 || h == 0) return false;
        float x = 2.0f * (float)mx / w - 1.0f, y = 1.0f - 2.0f * (float)my / h;
        glm::mat4 inv = glm::inverse(viewProj);            // nazad u prostor sveta
        glm::vec4 a = inv * glm::vec4(x, y, -1, 1), b = inv * glm::vec4(x, y, 1, 1);
        glm::vec3 from = glm::vec3(a) / a.w;
        return rayOnSlot(from, glm::vec3(b) / b.w - from);
    }

    // true ako zrak u prostoru sveta pogadja otvor za zeton. sa nisanom: pozicija kamere i pravac pogleda
    bool rayOnSlot(const glm::vec3& worldFrom, const glm::vec3& worldDir) const
    {
        glm::mat4 inv = glm::inverse(base);                // u prostor masine
        glm::vec3 from = glm::vec3(inv * glm::vec4(worldFrom, 1)), dir = glm::vec3(inv * glm::vec4(worldDir, 0));
        if (dir.z >= 0.0f) return false;                   // gleda se otpozadi
        float t = (slotPos.z + 0.16f - from.z) / dir.z;
        if (t < 0.0f) return false;                        // otvor je iza posmatraca
        glm::vec3 hit = from + dir * t;
        return std::abs(hit.x - slotPos.x) < 0.5f && std::abs(hit.y - slotPos.y) < 0.65f;
    }

    // sve neprovidno. igracke crtati posle ovoga, a pre drawGlass()
    void draw(const glm::mat4& viewProj, const glm::vec3& cameraPos)
    {
        GLint old = begin(viewProj, cameraPos, 1.0f);
        const glm::mat4 I(1.0f);

        glUniform1f(glGetUniformLocation(program, "specular"), 0.0f);        // drvo je mat
        if (showFloor) putTwoSided(floor, I);
        glUniform1f(glGetUniformLocation(program, "specular"), shininess);
        putTwoSided(cabinet, I);
        putTwoSided(slot, glm::translate(I, slotPos));

        glm::vec3 glow = lampColor();
        glUniform3fv(glGetUniformLocation(program, "emission"), 1, glm::value_ptr(glow));
        put(lamp, glm::scale(glm::translate(I, lampPos), glm::vec3(lampRadius)));
        glUniform3f(glGetUniformLocation(program, "emission"), 0, 0, 0);

        // sina prati x, kolica prate x i z
        put(rail,    glm::translate(I, glm::vec3(pos.x, railY, 0)));
        put(trolley, glm::translate(I, glm::vec3(pos.x, railY, pos.z)));

        // sajla je duga 1 i visi od svog vrha, pa kad se y skalira
        // rastojanjem uvek stize od kolica do kandze
        glm::mat4 c = glm::translate(I, glm::vec3(pos.x, cableTopY, pos.z));
        put(cable, glm::scale(c, glm::vec3(1, cableTopY - pos.y, 1)));

        // sama kandza
        glm::mat4 claw = glm::translate(I, pos);
        put(body, claw);
        for (int i = 0; i < 3; i++)
            put(finger[i], fingerMatrix(i));
        glUseProgram(old);
    }

    // stakla. pozvati na kraju, posle svega neprovidnog
    void drawGlass(const glm::mat4& viewProj, const glm::vec3& cameraPos)
    {
        GLint old = begin(viewProj, cameraPos, 0.12f);
        GLboolean blend = glIsEnabled(GL_BLEND);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        putTwoSided(glass, glm::mat4(1.0f));
        glDepthMask(GL_TRUE);
        if (!blend) glDisable(GL_BLEND);
        glUseProgram(old);
    }

private:
    enum State { Idle, Down, Closing, Up, Opening };
    State state = Idle;
    enum Phase { Off, Playing, Won };                         // nema zetona / kandza radi / igracka ceka u rupi
    Phase phase = Off;
    float wonTime = 0.0f;
    bool closedNow = false, openedNow = false, spaceWasDown = false;
    int held = -1, target = -1;                               // indeksi u toys, -1 = nijedna
    int pushed = 0;                                           // poslednje guranje pri zatvaranju: -1 levo, +1 desno
    glm::vec3 holdOffset = glm::vec3(0.0f);                   // igracka koju kandza drzi, u odnosu na kandzu

    // izmereno na modelu
    static constexpr float topY = 13.2f, railY = 17.355f, cableTopY = 17.33f;
    static constexpr float limitX = 2.6f, limitZ = 3.6f;      // da prsti ostanu unutar stakla
    static constexpr float closedDegrees = 50.0f;
    static constexpr float bodyBottom = 1.13f;                // od pos do donje strane tela kandze
    static constexpr float prizeFloorY = 6.04f, pitFloorY = 2.77f, chuteTopY = 7.96f;
    static constexpr float wallLimit = 4.5f;                  // igracke ostaju najvise ovoliko od centra
    static constexpr float holeX0 = -4.0f, holeX1 = -1.6f, holeZ0 = 1.6f, holeZ1 = 4.0f, chuteWall = 0.08f;

    const glm::vec3 lampPos = glm::vec3(0.0f, 21.15f, 0.0f);  // krov je na 20.11
    static constexpr float lampRadius = 1.1f;
    static constexpr float shininess = 0.25f;                 // jacina odsjaja svega osim poda

    ObjPart cabinet, floor, glass, slot, lamp, rail, trolley, cable, body, finger[3];
    GLuint program = 0;

    // najniza visina kandze: malo iznad dna, ili iznad zidova rupe
    static bool overChute(float x, float z) { return x < 0.9f && z > 0.8f; }
    static float lowestY(const glm::vec3& p) { return overChute(p.x, p.z) ? 11.6f : 9.65f; }
    void slide(const glm::vec3& d)
    {
        glm::vec3 p = pos + d;
        p.x = glm::clamp(p.x, -limitX, limitX);
        p.z = glm::clamp(p.z, -limitZ, limitZ);
        if (held >= 0)                                        // i igracka koja se nosi mora da ostane unutar stakla
        {
            glm::vec3 lo = holdOffset + toys[held].lo, hi = holdOffset + toys[held].hi;
            p.x = glm::clamp(p.x, -wallLimit - lo.x, wallLimit - hi.x);
            p.z = glm::clamp(p.z, -wallLimit - lo.z, wallLimit - hi.z);
        }
        if (p.y >= lowestY(p)) pos = p;                       // da ne prodje kroz zid rupe
    }

    // ---- sudari ----
    glm::mat4 fingerMatrix(int i) const                       // iz prostora prsta u prostor masine
    {
        const float hingeZ[3] = { 0.0f, 0.41172f, -0.41172f };
        const float side[3]   = { 1.0f, -1.0f, -1.0f };       // prst 1 je levo
        glm::mat4 f = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0, -0.95623f, hingeZ[i]));
        return glm::rotate(f, side[i] * grip * glm::radians(closedDegrees), glm::vec3(0, 0, 1));
    }

    // svaki prst se proverava kao tri duzi kroz njegovu sredinu: sarka - zglob - zglob - vrh
    bool fingerTouches(int i, const Toy& toy) const
    {
        const glm::vec2 joints[4] = { { 0.0f, 0.0f }, { 1.1f, 0.0f }, { 2.05f, -0.75f }, { 2.1f, -1.17f } };
        glm::mat4 m = fingerMatrix(i);
        float side = i == 0 ? -1.0f : 1.0f;
        glm::vec3 p[4];
        for (int k = 0; k < 4; k++) p[k] = glm::vec3(m * glm::vec4(side * joints[k].x, joints[k].y, 0, 1));
        return toy.crossedBy(p[0], p[1]) || toy.crossedBy(p[1], p[2]) || toy.crossedBy(p[2], p[3]);
    }
    bool fingersTouchAnyToy() const
    {
        for (const Toy& toy : toys)
            if (toy.state == Toy::Resting)
                for (int i = 0; i < 3; i++) if (fingerTouches(i, toy)) return true;
        return false;
    }

    // igracka oko koje se kandza zatvara: ona koja dodiruje telo kandze ili (na dnu) ona izmedju prstiju
    int toyUnderClaw(bool bottom) const
    {
        for (int i = 0; i < (int)toys.size(); i++)
        {
            if (toys[i].state != Toy::Resting) continue;
            if (toys[i].crossedBy(pos, pos - glm::vec3(0, bodyBottom, 0))) return i;
            if (bottom && toys[i].crossedBy(pos + glm::vec3(-1.5f, -2.3f, 0), pos + glm::vec3(1.5f, -2.3f, 0))) return i;
        }
        return -1;
    }

    // zatvara se dok igracka nije stisnuta sa obe strane. ako dodiruje samo jedna strana, gura igracku ka drugoj
    void closeAround(Toy& toy, float dt)
    {
        bool left = fingerTouches(0, toy), right = fingerTouches(1, toy) || fingerTouches(2, toy);
        if ((left && right) || (left && pushed < 0) || (right && pushed > 0))
        {
            toy.state = Toy::Held;
            held = target;
            holdOffset = toy.pos - pos;
            closedNow = true;
            state = Up;
        }
        else if (left || right)
        {
            pushed = left ? 1 : -1;
            toy.pos.x += pushed * moveSpeed * dt;
        }
        else if (close(dt)) state = Up;                       // izmakla je: nazad gore, prazna
    }

    // ---- pustanje ----
    void drop(Toy& toy)
    {
        toy.state = Toy::Falling;
        toy.speed = 0.0f;
        toy.from = toy.to = toy.pos;
        glm::vec3 c = toy.pos + 0.5f * (toy.lo + toy.hi);
        toy.toPit = c.x > holeX0 && c.x < holeX1 && c.z > holeZ0 && c.z < holeZ1;
        if (toy.toPit)
        {
            toy.to.x = fit(toy.pos.x, toy.lo.x, toy.hi.x, holeX0, holeX1);
            toy.to.z = fit(toy.pos.z, toy.lo.z, toy.hi.z, holeZ0, holeZ1);
            toy.to.y = pitFloorY - toy.lo.y;                  // uvek je prazno: nova runda pocinje tek kad se igracka uzme
        }
        else
        {
            glm::vec2 spot = freeSpot(toy);
            toy.to = glm::vec3(spot.x, prizeFloorY - toy.lo.y, spot.y);
        }
    }

    bool toyFallingToPit() const
    {
        for (const Toy& toy : toys) if (toy.state == Toy::Falling && toy.toPit) return true;
        return false;
    }

    // pada pravo dole i sklizne sa zida rupe ili drugih igracaka pre nego sto stigne do njihove visine
    void fall(Toy& toy, float dt)
    {
        toy.speed += gravity * dt;
        toy.pos.y = glm::max(toy.to.y, toy.pos.y - toy.speed * dt);
        float slideEnd = chuteTopY + 0.5f - toy.lo.y;
        float t = toy.from.y > slideEnd ? glm::clamp((toy.from.y - toy.pos.y) / (toy.from.y - slideEnd), 0.0f, 1.0f) : 1.0f;
        toy.pos.x = glm::mix(toy.from.x, toy.to.x, t);
        toy.pos.z = glm::mix(toy.from.z, toy.to.z, t);
        if (toy.pos.y <= toy.to.y) toy.state = toy.toPit ? Toy::InPit : Toy::Resting;
    }

    // pomera p sto manje moze, tako da [p + lo, p + hi] bude izmedju a i b
    static float fit(float p, float lo, float hi, float a, float b)
    {
        if (hi - lo > b - a) return 0.5f * (a + b - lo - hi); // prevelika: centriraj je
        return glm::clamp(p, a - lo, b - hi);
    }

    // najblize mesto na dnu masine gde igracka nista ne dodiruje i kandza moze opet da je dohvati
    glm::vec2 freeSpot(const Toy& toy) const
    {
        for (float r = 0.0f; r < 10.0f; r += 0.1f)
            for (int a = 0; a < 360; a += 15)
            {
                glm::vec2 p = glm::vec2(toy.pos.x, toy.pos.z)
                            + r * glm::vec2(std::cos(glm::radians((float)a)), std::sin(glm::radians((float)a)));
                if (isFree(toy, p)) return p;
            }
        return glm::vec2(toy.pos.x, toy.pos.z);
    }
    bool isFree(const Toy& toy, const glm::vec2& p) const
    {
        glm::vec2 lo = p + glm::vec2(toy.lo.x, toy.lo.z), hi = p + glm::vec2(toy.hi.x, toy.hi.z), c = 0.5f * (lo + hi);
        auto overlaps = [&](float x0, float x1, float z0, float z1) { return lo.x < x1 && hi.x > x0 && lo.y < z1 && hi.y > z0; };

        if (lo.x < -wallLimit || hi.x > wallLimit || lo.y < -wallLimit || hi.y > wallLimit) return false;
        if (std::abs(c.x) > limitX || std::abs(c.y) > limitZ || overChute(c.x, c.y)) return false;
        if (overlaps(holeX0 - chuteWall, holeX1 + chuteWall, holeZ0 - chuteWall, holeZ1 + chuteWall)) return false;
        for (const Toy& o : toys)
            if (&o != &toy && o.state == Toy::Resting && overlaps(o.pos.x + o.lo.x, o.pos.x + o.hi.x, o.pos.z + o.lo.z, o.pos.z + o.hi.z)) return false;
        return true;
    }

    GLint begin(const glm::mat4& viewProj, const glm::vec3& cameraPos, float alpha)
    {
        GLint old = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &old);
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program, "viewProj"), 1, GL_FALSE, glm::value_ptr(viewProj));
        glUniform3fv(glGetUniformLocation(program, "cameraPos"), 1, glm::value_ptr(cameraPos));
        glUniform3fv(glGetUniformLocation(program, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform1f(glGetUniformLocation(program, "alpha"), alpha);
        glUniform1f(glGetUniformLocation(program, "specular"), shininess);
        glUniform3fv(glGetUniformLocation(program, "lampPos"), 1, glm::value_ptr(lampPosition()));
        glUniform3fv(glGetUniformLocation(program, "lampColor"), 1, glm::value_ptr(lampColor()));
        glUniform1f(glGetUniformLocation(program, "lampRange"), lampRange());
        glUniform3f(glGetUniformLocation(program, "emission"), 0, 0, 0);
        glUniform1i(glGetUniformLocation(program, "tex"), 0);
        return old;
    }
    void put(const ObjPart& part, const glm::mat4& local)
    {
        glm::mat4 m = base * local;
        glm::mat3 n = glm::transpose(glm::inverse(glm::mat3(m)));
        glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, glm::value_ptr(m));
        glUniformMatrix3fv(glGetUniformLocation(program, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(n));
        part.draw();
    }

    // za delove koji su otvorene povrsine (tanki zidovi, stakla), a ne zatvorena tela: vide se obe strane,
    // pa se crtaju bez odstranjivanja zadnjih lica. prethodno podesavanje se vraca
    void putTwoSided(const ObjPart& part, const glm::mat4& local)
    {
        GLboolean culling = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_CULL_FACE);
        put(part, local);
        if (culling) glEnable(GL_CULL_FACE);
    }
};
