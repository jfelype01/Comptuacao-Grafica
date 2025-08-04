#define _USE_MATH_DEFINES
#include <GL/glut.h>
#include <cmath>
#include <iostream>
#include <algorithm>
#include <string>
#define STB_IMAGE_IMPLEMENTATION
#include "./stb_image.h"
const std::string ASSETS_PATH = "assets/";


#define res         1
#define SW          160*res
#define SH          120*res
#define SW2         (SW/2)
#define SH2         (SH/2)
#define pixelScale  4/res
#define GLSW        (SW*pixelScale)
#define GLSH        (SH*pixelScale)

//textures
#include "textures/T_wall.h"
#include "textures/T_floor.h"
#include "textures/T_ceiling.h"
#include "textures/T_NUMBERS.h"
#include "textures/T_VIEW2D.h"
#include "textures/T_00.h"
#include "textures/T_01.h"
#include "textures/T_02.h"
#include "textures/T_03.h"
#include "textures/T_04.h"
#include "textures/T_05.h"
#include "textures/T_06.h"
#include "textures/T_07.h"
#include "textures/T_08.h"
#include "textures/T_09.h"
#include "textures/T_10.h"
#include "textures/T_11.h"
#include "textures/T_12.h"
#include "textures/T_13.h"
#include "textures/T_14.h"
#include "textures/T_15.h"
#include "textures/T_16.h"
#include "textures/T_17.h"
#include "textures/T_18.h"
#include "textures/T_19.h"
int numText = 22;                          //number of textures
int numSect = 0;                          //number of sectors
int numWall = 0;                          //number of walls

GLuint enemyTexture[8][4];
GLuint enemyAttackTexture[8][3];

using namespace std;

enum EnemyDirection {
    DIR_E = 0,   // Leste (0-45 graus aprox.)
    DIR_NE = 1,  // Nordeste (45-90 graus aprox.)
    DIR_N = 2,   // Norte (90-135 graus aprox.)
    DIR_NW = 3,  // Noroeste (135-180 graus aprox.)
    DIR_W = 4,   // Oeste (180-225 graus aprox.)
    DIR_SW = 5,  // Sudoeste (225-270 graus aprox.)
    DIR_S = 6,   // Sul (270-315 graus aprox.)
    DIR_SE = 7   // Sudeste (315-360/0 graus aprox.)
};

typedef struct {
    int x, y, z;     // posição no mundo
    int hp;          // vida do inimigo
    bool alive;      // estado
    int spriteFrame; // frame da animação do sprite
    int enemycount; // contador de inimigos
    float speed; // velocidade do inimigo
    int currentDirection;
	int state; // estado do inimigo (0: idle, 1: moving, 2: attacking, 3: dead)
    int attackFrameCount;
} ENEMY; ENEMY inimigo;


typedef struct {
    int lastX, lastY;
    int first;
    float sensibilidade;
    int mouse_dx;
    int mouse_dy;
} MOUSE;
MOUSE Mouse;


typedef struct {
    int frame1, frame2;
}TIME;
TIME T;

typedef struct {
    int w, s, a, d;
    int strafeLeft, strafeRight;
    int move;
}KEYS;
KEYS K;

typedef struct {
    double cos[360];
    double sin[360];
}MATH;
MATH M;

typedef struct {
    int x, y, z;
    int angle;
    int look;
} PLAYER;
PLAYER P;

typedef struct {
    int x1, y1;
    int x2, y2;
    int color;
    int d;
    int wt, u, v;            //wall texture and u/v tile
    int shade;             //shade of the wall
}WALLS;
WALLS W[660];

typedef struct {
    int ws, we;
    int z1, z2;
    int d;
    int c1, c2;
    int st, ss;             //surface texture, surface scale 
    int surf[SW];
    int surface;
}SECTORS;
SECTORS S[128];

typedef struct
{
    int w, h;                             //texture width/height
    const unsigned char* name;           //texture name
}TexureMaps; TexureMaps Textures[64]; //increase for more textures

GLuint floorTexture;

void EnemyInit() {
    inimigo.x = 100; // em frente ao player, ajuste conforme o mapa
    inimigo.y = 100;
    inimigo.z = 0;
    inimigo.hp = 100;
    inimigo.alive = true;
    inimigo.spriteFrame = 0;
    inimigo.enemycount = 0;
    inimigo.speed = 1.5f; // ajuste para mais rápido ou lento

    inimigo.attackFrameCount = 0;
}

void EnemyUpdate() {
    if (!inimigo.alive) return;

    float target_dx = P.x - inimigo.x;
    float target_dy = P.y - inimigo.y;
    float dist = sqrt(target_dx * target_dx + target_dy * target_dy);

    const float ATTACK_DISTANCE = 30.0f; // Distância para o inimigo começar a atacar
    const float ATTACK_ANIMATION_SPEED = 20.0f; // Quantos updates por frame de ataque (menor = mais rápido)
    const float ATTACK_COOLDOWN_TIME = 30.0f; // Tempo entre ataques (em updates, após o ataque terminar)

    // Calcular o ângulo do vetor inimigo -> jogador para a direção do sprite
    float angleToPlayerRad = atan2(target_dy, target_dx);
    float angleToPlayerDeg = angleToPlayerRad * 180.0f / M_PI;
    if (angleToPlayerDeg < 0) {
        angleToPlayerDeg += 360.0f;
    }

    // Definir a direção para onde o inimigo "está olhando" com base no jogador
    // Isso é usado para selecionar o sprite de caminhada E de ataque
    int desiredDirection;
    // Lógica para as 3 direções (frente, diagonal direita, diagonal esquerda)
    if (angleToPlayerDeg >= 30.0f && angleToPlayerDeg < 150.0f) {
        desiredDirection = DIR_N; // Norte (Frente)
    }
    else if (angleToPlayerDeg >= 300.0f || angleToPlayerDeg < 30.0f) {
        desiredDirection = DIR_NE; // Nordeste (Diagonal Direita)
    }
    else { // angleToPlayerDeg >= 150.0f && angleToPlayerDeg < 300.0f
        desiredDirection = DIR_NW; // Noroeste (Diagonal Esquerda)
    }
    inimigo.currentDirection = desiredDirection; // Atualiza a direção de animação


    // --- Lógica de Estados do Inimigo ---
    switch (inimigo.state) {
    case 2: // Caso inimigo.state == 2
    {
        inimigo.attackFrameCount++;
        // Avança para o próximo frame da animação de ataque
        inimigo.spriteFrame = (inimigo.attackFrameCount / (int)ATTACK_ANIMATION_SPEED);

        // Se a animação de ataque terminou (todos os 3 frames foram exibidos)
        if (inimigo.spriteFrame >= 3) {
            inimigo.state = 0; // Volta para o estado IDLE (espera/cooldown)
            inimigo.spriteFrame = 0; // Reseta o frame para o próximo ciclo
            inimigo.attackFrameCount = 0; // Reseta o contador de frames de ataque
            inimigo.enemycount = 0; // Inicia o cooldown usando enemycount
        }
        // Durante o ataque, o inimigo não se move
        break;
    }

    case 0: // Caso inimigo.state == 0
    {
        inimigo.spriteFrame = 0; // Garante que o sprite esteja no primeiro frame (idle)
        inimigo.enemycount++; // Incrementa o contador para o cooldown

        // Se o cooldown terminou E o inimigo está perto o suficiente para atacar
        if (inimigo.enemycount >= ATTACK_COOLDOWN_TIME && dist < ATTACK_DISTANCE) {
            inimigo.state = 2; // Inicia um novo ataque
            inimigo.attackFrameCount = 0;
            inimigo.spriteFrame = 0;
        }
        // Se o cooldown terminou MAS o inimigo está longe, ele volta a andar
        else if (inimigo.enemycount >= ATTACK_COOLDOWN_TIME && dist >= ATTACK_DISTANCE) {
            inimigo.state = 1;
            inimigo.enemycount = 0; // Reseta para a animação de caminhada
        }
        break;
    }

    case 1: // Caso inimigo.state == 1
    {
        if (dist < ATTACK_DISTANCE) {
            inimigo.state = 0; // Chegou perto, vai para IDLE para esperar o ataque
            inimigo.enemycount = 0; // Inicia o cooldown
            inimigo.spriteFrame = 0; // Volta para um frame parado
            break; // Não faz mais nada neste update
        }

        // Inimigo anda
        float normalized_move_dx = target_dx / dist;
        float normalized_move_dy = target_dy / dist;
        inimigo.x += normalized_move_dx * inimigo.speed;
        inimigo.y += normalized_move_dy * inimigo.speed;

        // Animação de caminhada
        inimigo.enemycount++;
        if (inimigo.enemycount >= 10) { // Velocidade da animação de caminhada
            inimigo.spriteFrame = (inimigo.spriteFrame + 1) % 4; // 4 frames de caminhada
            inimigo.enemycount = 0;
        }
        break;
    }

    case 3: // Caso inimigo.state == 3 (se não for explicitamente definido)
    {
        // Lógica para inimigo morto (animação de morte, desaparecimento, etc.)
        break;
    }
    }
}

void drawEnemySprite() {
    if (!inimigo.alive) return;

    double cos1 = M.cos[(int)P.angle % 360], sin1 = M.sin[(int)P.angle % 360];

    int dx = inimigo.x - P.x;
    int dy = inimigo.y - P.y;

    double wx = dx * cos1 - dy * sin1;
    double wy = dy * cos1 + dx * sin1;

    if (wy <= 1) return; // Atrás ou muito próximo

    double wz = (inimigo.z - P.z) + ((P.look * wy) / 32.0);

    int screenX = wx * 200 / wy + SW2;
    int screenY = wz * 200 / wy + SH2;

    int spriteSize = 20 * 200 / wy; // Ajuste este 20 para o tamanho base do inimigo

    // ... (texX1, texY1, etc., permanecem 0.0f e 1.0f para o sprite inteiro) ...

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);

    // *** SELEÇÃO DA TEXTURA COM BASE NO ESTADO, DIREÇÃO E FRAME ***
    if (inimigo.state == 2) {
        // Usa as texturas de ataque
        if (inimigo.currentDirection >= 0 && inimigo.currentDirection < 8 &&
            inimigo.spriteFrame >= 0 && inimigo.spriteFrame < 3) { // 3 frames para ataque
            glBindTexture(GL_TEXTURE_2D, enemyAttackTexture[inimigo.currentDirection][inimigo.spriteFrame]);
        }
        else {
            // Fallback para ataque (ex: primeiro frame de ataque Norte)
            glBindTexture(GL_TEXTURE_2D, enemyAttackTexture[DIR_N][0]);
        }
    }
    else {
        // Usa as texturas de caminhada/idle
        if (inimigo.currentDirection >= 0 && inimigo.currentDirection < 8 &&
            inimigo.spriteFrame >= 0 && inimigo.spriteFrame < 4) { // 4 frames para caminhada
            glBindTexture(GL_TEXTURE_2D, enemyTexture[inimigo.currentDirection][inimigo.spriteFrame]);
        }
        else {
            // Fallback para caminhada (ex: primeiro frame de caminhada Norte)
            glBindTexture(GL_TEXTURE_2D, enemyTexture[DIR_N][0]);
        }
    }
    glColor3ub(255, 255, 255);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2i((screenX - spriteSize) * pixelScale, (screenY + spriteSize) * pixelScale); // BL
    glTexCoord2f(1.0f, 0.0f); glVertex2i((screenX + spriteSize) * pixelScale, (screenY + spriteSize) * pixelScale); // BR
    glTexCoord2f(1.0f, 1.0f); glVertex2i((screenX + spriteSize) * pixelScale, (screenY - spriteSize) * pixelScale); // TR
    glTexCoord2f(0.0f, 1.0f); glVertex2i((screenX - spriteSize) * pixelScale, (screenY - spriteSize) * pixelScale); // TL
    glEnd();

    glDisable(GL_BLEND);
}

void load()
{
    FILE* fp = NULL;
    if (fopen_s(&fp, "level.h", "r") != 0 || fp == NULL) { printf("Error opening level.h"); return; }
    int s, w;

    if (fscanf_s(fp, "%i", &numSect) != 1) { fclose(fp); return; }   //number of sectors 

    for (s = 0; s < numSect; s++)      //load all sectors
    {
        if (fscanf_s(fp, "%i", &S[s].ws) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &S[s].we) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &S[s].z1) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &S[s].z2) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &S[s].st) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &S[s].ss) != 1) { fclose(fp); return; }
    }
    if (fscanf_s(fp, "%i", &numWall) != 1) { fclose(fp); return; }   //number of walls 
    for (s = 0; s < numWall; s++)      //load all walls
    {
        if (fscanf_s(fp, "%i", &W[s].x1) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &W[s].y1) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &W[s].x2) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &W[s].y2) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &W[s].wt) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &W[s].u) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &W[s].v) != 1) { fclose(fp); return; }
        if (fscanf_s(fp, "%i", &W[s].shade) != 1) { fclose(fp); return; }
    }
    if (fscanf_s(fp, "%i %i %i %i %i", &P.x, &P.y, &P.z, &P.angle, &P.look) != 5) { fclose(fp); return; } //player position, angle, look direction 
    fclose(fp);
}

void drawPixel(int x, int y, int r, int g, int b) {
    glColor3ub(r, g, b);;
    glBegin(GL_POINTS);
    glVertex2i(x * pixelScale + 2, y * pixelScale + 2);
    glEnd();
}

void mouseMotion(int x, int y) {
    const int centerX = GLSW / 2;
    const int centerY = GLSH / 2;
    const int threshold = 10;  // tolerância de movimento para evitar múltiplos warps

    if (Mouse.first) {
        Mouse.lastX = x;
        Mouse.lastY = y;
        Mouse.first = 0;
        return;
    }

    int dx = x - centerX;
    int dy = y - centerY;

    if (abs(dx) > threshold || abs(dy) > threshold) {
        P.angle += dx * Mouse.sensibilidade;
        if (P.angle >= 360) P.angle -= 360;
        if (P.angle < 0) P.angle += 360;

        P.look += dy * Mouse.sensibilidade;
        if (P.look > 90) P.look = 90;
        if (P.look < -90) P.look = -90;

        glutWarpPointer(centerX, centerY);

        Mouse.lastX = centerX;
        Mouse.lastY = centerY;
    }
}

// Adicione o protótipo da função antes de sua utilização
bool checaColisao(int nx, int ny);

void movePlayer() {
    int dx = M.sin[P.angle] * 10.0;
    int dy = M.cos[P.angle] * 10.0;

    int nx = P.x;
    int ny = P.y;

    if (K.w == 1 && K.move == 0) {
        nx += dx;
        ny += dy;
    }
    if (K.s == 1 && K.move == 0) {
        nx -= dx;
        ny -= dy;
    }
    if (K.a == 1 && K.move == 0) {
        nx -= dy;
        ny += dx;
    }
    if (K.d == 1 && K.move == 0) {
        nx += dy;
        ny -= dx;
    }

    // Modo 'm' (move vertical e look) permanece igual
    if (K.a == 1 && K.move == 1) {
        P.look -= 1;
    }
    if (K.d == 1 && K.move == 1) {
        P.look += 1;
    }
    if (K.w == 1 && K.move == 1) {
        P.z -= 4;
    }
    if (K.s == 1 && K.move == 1) {
        P.z += 4;
    }

    // Checa colisão antes de aplicar movimento
    if (!checaColisao(nx, ny)) {
        P.x = nx;
        P.y = ny;
    }
}

void clearBackground() {
    int x, y;
    for (y = 0; y < SH; y++) {
        for (x = 0; x < SW; x++) {
            drawPixel(x, y, 0, 60, 130);
        }
    }
}

void clipBehindPlayer(int* x1, int* y1, int* z1, int x2, int y2, int z2) {
    double da = *y1;
    double db = y2;
    double d = da - db;
    if (d == 0) {
        d = 1;
    }

    double s = da / d;
    *x1 = *x1 + s * (x2 - (*x1));
    *y1 = *y1 + s * (y2 - (*y1));
    if (*y1 == 0) {
        *y1 = 1;
    }
    *z1 = *z1 + s * (z2 - (*z1));

}

void drawWall(int x1, int x2, int b1, int b2, int t1, int t2, int s, int w, int frontBack) {
	int wt = W[w].wt;

    double ht = 0, ht_step = (double)Textures[wt].w * W[w].u / (double)(x2 - x1);



    int dx = x2 - x1;
    if (dx == 0) dx = 1;
    int dyb = b2 - b1;
    int dyt = t2 - t1;
    int xstep = x1;

    if (x1 < 0) {
        ht -= ht_step * x1;
    }

    x1 = std::max(0, std::min(x1, SW));
    x2 = std::max(0, std::min(x2, SW));

    for (int x = x1; x < x2; x++) {
        int y1 = dyb * (x - xstep + 0.5) / dx + b1;
        int y2 = dyt * (x - xstep + 0.5) / dx + t1;

		double vt = 0, vt_step = (double)Textures[wt].h * W[w].v / (double)(y2 - y1);

        if (y1 < 0) {
            vt -= vt_step * y1;
        }
        y1 = std::max(0, std::min(y1, SH));
        y2 = std::max(0, std::min(y2, SH));

        if (frontBack == 0) {
            if (S[s].surface == 1) {
                S[s].surf[x] = y1;
            }
            if (S[s].surface == 2) {
                S[s].surf[x] = y2;
			}
            for (int y = y1; y < y2; y++) {
                int pixel = (int) (Textures[wt].h - (int) vt % Textures[wt].h - 1) * 3 * Textures[wt].w + ((int)ht % Textures[wt].w) * 3;
                int r = Textures[wt].name[pixel + 0] - W[w].shade/2;
                int g = Textures[wt].name[pixel + 1] - W[w].shade/2;
                int b = Textures[wt].name[pixel + 2] - W[w].shade/2;

				if (r < 0) r = 0;
				if (g < 0) g = 0;
				if (b < 0) b = 0;

                drawPixel(x, y, r, g, b);
                vt += vt_step;
            }
            ht += ht_step;
        }
        if (frontBack == 1) {
            //for (int y = y1; y < y2; y++) drawPixel(x, y, 255, 0, 0);


            int xo = SW / 2;
            int yo = SH / 2;

            double fov = 200;
            int x2 = x - xo;
            int wo;
            double tile = S[s].ss * 7;

            if (S[s].surface == 1) {
                y2 = S[s].surf[x];
                wo = S[s].z1;
            }
            if (S[s].surface == 2) {
                y1 = S[s].surf[x];
                wo = S[s].z2;
            }

            double lookUpDown = -P.look * 6.2;

            if (lookUpDown > SH) {
                lookUpDown = SH;
            }

            double moveUpDown = (double) (P.z - wo) / (double) yo;

            if (moveUpDown == 0) {
                moveUpDown == 0.001;
            }

            int ys = y1 - yo, ye = y2 - yo;

            for (int y = ys; y < ye; y++) {
                float z = y + lookUpDown;
                if (z == 0) {
                    z = 0.0001;
                }
                double fx = x2 / z * moveUpDown * tile;
                double fy = fov / z * moveUpDown * tile;

                double rx = fx * M.sin[P.angle] - fy * M.cos[P.angle] + (P.y / 60.0 * tile);
                double ry = fx * M.cos[P.angle] + fy * M.sin[P.angle] - (P.x / 60.0) * tile;

                if (rx < 0) rx = -rx + 1;
                if (ry < 0) ry = -ry + 1;

                int st = S[s].st;
                int pixel = (int)(Textures[st].h - (int)ry % Textures[st].h - 1) * 3 * Textures[st].w + ((int)rx % Textures[st].w) * 3;
                int r = Textures[st].name[pixel + 0];
				int g = Textures[st].name[pixel + 1];
				int b = Textures[st].name[pixel + 2];

                drawPixel(x2 + xo, y + yo, r, g, b);
            }
        }
    }
}

int dist(int x1, int y1, int x2, int y2) {
    int distance = sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
    return distance;
}

void draw3D() {
    int x, s, w, frontBack, cycles, wx[4], wy[4], wz[4];
    double cos1 = M.cos[P.angle], sin1 = M.sin[P.angle];

    sort(S, S + numSect, [](const SECTORS& a, const SECTORS& b) {
        return a.d > b.d;
        });

    for (s = 0; s < numSect; s++) {
        S[s].d = 0;

        if (P.z < S[s].z1) {
            S[s].surface = 1;
            cycles = 2;
            for(x = 0; x < SW; x++) {
                S[s].surf[x] = SH;
			}
        }
        else if (P.z > S[s].z2) {
            S[s].surface = 2;
			cycles = 2;
            for (x = 0; x < SW; x++) {
                S[s].surf[x] = 0;
            }
        }
        else {
            S[s].surface = 0;
			cycles = 1;
        }

        for (frontBack = 0; frontBack < cycles; frontBack++) {
            for (w = S[s].ws; w < S[s].we; w++) {

                int x1 = W[w].x1 - P.x, y1 = W[w].y1 - P.y;
                int x2 = W[w].x2 - P.x, y2 = W[w].y2 - P.y;

                if (frontBack == 1) {
                    swap(x1, x2);
                    swap(y1, y2);
                }

                wx[0] = x1 * cos1 - y1 * sin1;
                wx[1] = x2 * cos1 - y2 * sin1;
                wx[2] = wx[0];
                wx[3] = wx[1];

                wy[0] = y1 * cos1 + x1 * sin1;
                wy[1] = y2 * cos1 + x2 * sin1;
                wy[2] = wy[0];
                wy[3] = wy[1];

                W[w].d = dist(0, 0, (wx[0] + wx[1]) / 2, (wy[0] + wy[1]) / 2);
                S[s].d += W[w].d;

                wz[0] = S[s].z1 - P.z + ((P.look * wy[0]) / 32.0);
                wz[1] = S[s].z1 - P.z + ((P.look * wy[1]) / 32.0);
                wz[2] = S[s].z2 - P.z + ((P.look * wy[0]) / 32.0);
                wz[3] = S[s].z2 - P.z + ((P.look * wy[1]) / 32.0);

                if (wy[0] < 1 && wy[1] < 1) {
                    continue;
                }
                if (wy[0] < 1) {
                    clipBehindPlayer(&wx[0], &wy[0], &wz[0], wx[1], wy[1], wz[1]);
                    clipBehindPlayer(&wx[2], &wy[2], &wz[2], wx[3], wy[3], wz[3]);
                }
                if (wy[1] < 1) {
                    clipBehindPlayer(&wx[1], &wy[1], &wz[1], wx[0], wy[0], wz[0]);
                    clipBehindPlayer(&wx[3], &wy[3], &wz[3], wx[2], wy[2], wz[2]);
                }


                wx[0] = wx[0] * 200 / wy[0] + SW2;
                wy[0] = wz[0] * 200 / wy[0] + SH2;

                wx[1] = wx[1] * 200 / wy[1] + SW2;
                wy[1] = wz[1] * 200 / wy[1] + SH2;

                wx[2] = wx[2] * 200 / wy[2] + SW2;
                wy[2] = wz[2] * 200 / wy[2] + SH2;

                wx[3] = wx[3] * 200 / wy[3] + SW2;
                wy[3] = wz[3] * 200 / wy[3] + SH2;

                drawWall(wx[0], wx[1], wy[0], wy[1], wy[2], wy[3], s, w, frontBack);
            }
            S[s].d /= (S[s].we - S[s].ws);
        }
    }
}

void testTextures() {
    int x, y, t;
    t = 0;

    for (y = 0; y < Textures[t].h; y++) {
        for (x = 0; x < Textures[t].w; x++) {
            int pixel = y * 3 * Textures[t].w + x * 3;
            int r = Textures[t].name[pixel + 0];
            int g = Textures[t].name[pixel + 1];
            int b = Textures[t].name[pixel + 2];

			drawPixel(x, y, r, g, b);
        }
    }
}

void floors() {
    int x, y;

    int xo = SW / 2;
    int yo = SH / 2;

    double fov = 200;
    double lookUpDown = -P.look * 4;

    if (lookUpDown > SH) {
		lookUpDown = SH;
    }

    double moveUpDown = P.z / 16.0;

    if (moveUpDown == 0) {
        moveUpDown == 0.001;
    }

    int ys = -yo, ye = -lookUpDown;

    if (moveUpDown < 0) {
        ys = -lookUpDown;
        ye = yo + lookUpDown;
    }

    for (int y = ys; y < ye; y++) {
        for (x = -xo; x < xo; x++) {
            float z = y + lookUpDown;
            if (z == 0) {
                z = 0.0001;
            }
            double fx = x / z * moveUpDown;
            double fy = fov / z * moveUpDown;

            double rx = fx * M.sin[P.angle] - fy * M.cos[P.angle] + (P.y / 30.0);
            double ry = fx * M.cos[P.angle] + fy * M.sin[P.angle] - (P.x / 30.0);

			if (rx < 0) rx = -rx + 1;
			if (ry < 0) ry = -ry + 1;

            if (fx < 0) fx = -fx + 1;
            if (fy < 0) fy = -fy + 1;

            if (rx <= 0 || ry <= 0 || rx >= 5 || ry >= 5) { continue; }

            if ((int)fx % 2 == (int)fy % 2) {
                drawPixel(x + xo, y + yo, 255, 0, 0);
            }
            else {
                drawPixel(x + xo, y + yo, 0, 255, 0);
            }
        }
    }
}

void display() {
    int x, y;
    if (T.frame1 - T.frame2 >= 16) {
        clearBackground(); // fundo azul
        if (Mouse.mouse_dx != 0 || Mouse.mouse_dy != 0) {
            P.angle += Mouse.mouse_dx * Mouse.sensibilidade * 0.5f;
            if (P.angle >= 360) P.angle -= 360;
            if (P.angle < 0)    P.angle += 360;

            P.look += Mouse.mouse_dy * Mouse.sensibilidade * 0.5f;
            if (P.look > 90)   P.look = 90;
            if (P.look < -90)  P.look = -90;

            // limpa acumuladores
            Mouse.mouse_dx = 0;
            Mouse.mouse_dy = 0;
        }
        EnemyUpdate();
        movePlayer();
		glDisable(GL_TEXTURE_2D);
        draw3D();
		drawEnemySprite(); // desenha o sprite do inimigo
        T.frame2 = T.frame1;
        glutSwapBuffers();
    }

    T.frame1 = glutGet(GLUT_ELAPSED_TIME);
    glutPostRedisplay();
}

void KeysDown(unsigned char key, int x, int y) {
    if (key == 'w') {
        K.w = 1;
    }
    if (key == 's') {
        K.s = 1;
    }
    if (key == 'a') {
        K.a = 1;
    }
    if (key == 'd') {
        K.d = 1;
    }
    if (key == 'm') {
        K.move = 1;
    }
    if (key == ',') {
        K.strafeLeft = 1;
    }
    if (key == '.') {
        K.strafeRight = 1;
    }
    if (key == 13) { load(); }
}

void KeysUp(unsigned char key, int x, int y) {
    if (key == 'w') {
        K.w = 0;
    }
    if (key == 's') {
        K.s = 0;
    }
    if (key == 'a') {
        K.a = 0;
    }
    if (key == 'd') {
        K.d = 0;
    }
    if (key == 'm') {
        K.move = 0;
    }
    if (key == ',') {
        K.strafeLeft = 0;
    }
    if (key == '.') {
        K.strafeRight = 0;
    }
}

double pointToSegmentDistance(double px, double py, double x1, double y1, double x2, double y2) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double l2 = dx * dx + dy * dy;
    if (l2 == 0.0) {
        dx = px - x1;
        dy = py - y1;
        return sqrt(dx * dx + dy * dy);
    }

    double t = ((px - x1) * dx + (py - y1) * dy) / l2;
    t = std::max(0.0, std::min(1.0, t));

    double projX = x1 + t * dx;
    double projY = y1 + t * dy;

    dx = px - projX;
    dy = py - projY;

    return sqrt(dx * dx + dy * dy);
}

bool checaColisao(int nx, int ny) {
    const double radius = 8.0;

    for (int s = 0; s < numSect; s++) {
        if (S[s].ws < 0 || S[s].we > numWall) continue;

        for (int w = S[s].ws; w < S[s].we; w++) {
            if (w < 0 || w >= numWall) continue;

            double d = pointToSegmentDistance(static_cast<double>(nx),
                static_cast<double>(ny),
                static_cast<double>(W[w].x1),
                static_cast<double>(W[w].y1),
                static_cast<double>(W[w].x2),
                static_cast<double>(W[w].y2));
            if (d < radius) {
                return true; // colisão detectada
            }
        }
    }
    return false;
}

GLuint LoadBMPTexture(const char* filename) {
    FILE* file = nullptr;
    errno_t err = fopen_s(&file, filename, "rb");
    if (err != 0 || file == nullptr) {
        std::cerr << "Erro: não foi possível abrir a textura " << filename << std::endl;
        return 0;
    }

    unsigned char header[54];
    fread(header, sizeof(unsigned char), 54, file);

    int width = *(int*)&header[18];
    int height = *(int*)&header[22];
    int size = 3 * width * height;

    unsigned char* data = new unsigned char[size];
    fread(data, sizeof(unsigned char), size, file);
    fclose(file);

    // BMP armazena em BGR, converte para RGB
    for (int i = 0; i < size; i += 3) {
        std::swap(data[i], data[i + 2]);
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
        GL_RGB, GL_UNSIGNED_BYTE, data);

    delete[] data;
    return textureID;
}

GLuint loadTextureEnemy(const char* filename) {
    int width, height, nrChannels;

    unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);

    if (!data) {
        std::cerr << "Erro STB: Não foi possível carregar a textura " << filename << ": " << stbi_failure_reason() << std::endl;
        return 0;
    }

    GLenum format;
    if (nrChannels == 1)
        format = GL_RED;
    else if (nrChannels == 3)
        format = GL_RGB;
    else if (nrChannels == 4)
        format = GL_RGBA;
    else {
        std::cerr << "Formato de canal não suportado para " << filename << std::endl;
        stbi_image_free(data);
        return 0;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

    stbi_image_free(data);
    return textureID;
}

void loadEnemyAnimationWalk() {
    // Nomes das subpastas ou prefixos de arquivos para cada direção
    const char* directionNames[] = {
        "E",   // 0: Leste (DIR_E)
        "FDE", // 1: Nordeste (DIR_NE)
        "F",   // 2: Norte (DIR_N)
        "FDD", // 3: Noroeste (DIR_NW)
        "D",   // 4: Oeste (DIR_W)
        "TDD", // 5: Sudoeste (DIR_SW)
        "T",   // 6: Sul (DIR_S)
        "TDE"  // 7: Sudeste (DIR_SE)
    };

    for (int dir = 0; dir < 8; ++dir) {
        for (int frame = 0; frame < 4; ++frame) {
            std::string filename = "A" + std::string(directionNames[dir]) + "0" + std::to_string(frame+1) + ".png";
            std::string fullPath = ASSETS_PATH + filename;

            enemyTexture[dir][frame] = loadTextureEnemy(fullPath.c_str());

            if (enemyTexture[dir][frame] == 0) {
                std::cerr << "Falha ao carregar a textura: " << filename << std::endl;
            }
        }
    }
}

void loadEnemyAttackTextures() {
    const char* frontDirectionPrefix = "F"; 
    GLuint tempFrontAttackTextures[3];

    for (int frame = 0; frame < 3; ++frame) {
        std::string filename = "T" + std::string(frontDirectionPrefix) + "0" + std::to_string(frame + 1) + ".png";
        std::string fullPath = ASSETS_PATH + filename;

        tempFrontAttackTextures[frame] = loadTextureEnemy(fullPath.c_str());

        if (tempFrontAttackTextures[frame] == 0) {
            std::cerr << "Falha ao carregar a textura de ataque frontal: " << filename << std::endl;
        }
    }
    for (int dir = 0; dir < 8; ++dir) {
        for (int frame = 0; frame < 3; ++frame) {
            enemyAttackTexture[dir][frame] = tempFrontAttackTextures[frame];
        }
    }
}

void init() {
    int i;
    for (i = 0; i < 360; i++) {
        M.cos[i] = cos(i * M_PI / 180);
        M.sin[i] = sin(i * M_PI / 180);
    }

    P.x = 70;
    P.y = -110;
    P.z = 20;
    P.angle = 0;
    P.look = 0;
	glEnable(GL_TEXTURE_2D);

    //define textures
    Textures[0].name = T_00; Textures[0].h = T_00_HEIGHT; Textures[0].w = T_00_WIDTH;
    Textures[1].name = T_01; Textures[1].h = T_01_HEIGHT; Textures[1].w = T_01_WIDTH;
    Textures[2].name = T_02; Textures[2].h = T_02_HEIGHT; Textures[2].w = T_02_WIDTH;
    Textures[3].name = T_03; Textures[3].h = T_03_HEIGHT; Textures[3].w = T_03_WIDTH;
    Textures[4].name = T_04; Textures[4].h = T_04_HEIGHT; Textures[4].w = T_04_WIDTH;
    Textures[5].name = T_05; Textures[5].h = T_05_HEIGHT; Textures[5].w = T_05_WIDTH;
    Textures[6].name = T_06; Textures[6].h = T_06_HEIGHT; Textures[6].w = T_06_WIDTH;
    Textures[7].name = T_07; Textures[7].h = T_07_HEIGHT; Textures[7].w = T_07_WIDTH;
    Textures[8].name = T_08; Textures[8].h = T_08_HEIGHT; Textures[8].w = T_08_WIDTH;
    Textures[9].name = T_09; Textures[9].h = T_09_HEIGHT; Textures[9].w = T_09_WIDTH;
    Textures[10].name = T_10; Textures[10].h = T_10_HEIGHT; Textures[10].w = T_10_WIDTH;
    Textures[11].name = T_11; Textures[11].h = T_11_HEIGHT; Textures[11].w = T_11_WIDTH;
    Textures[12].name = T_12; Textures[12].h = T_12_HEIGHT; Textures[12].w = T_12_WIDTH;
    Textures[13].name = T_13; Textures[13].h = T_13_HEIGHT; Textures[13].w = T_13_WIDTH;
    Textures[14].name = T_14; Textures[14].h = T_14_HEIGHT; Textures[14].w = T_14_WIDTH;
    Textures[15].name = T_15; Textures[15].h = T_15_HEIGHT; Textures[15].w = T_15_WIDTH;
    Textures[16].name = T_16; Textures[16].h = T_16_HEIGHT; Textures[16].w = T_16_WIDTH;
    Textures[17].name = T_17; Textures[17].h = T_17_HEIGHT; Textures[17].w = T_17_WIDTH;
    Textures[18].name = T_18; Textures[18].h = T_18_HEIGHT; Textures[18].w = T_18_WIDTH;
    Textures[19].name = T_19; Textures[19].h = T_19_HEIGHT; Textures[19].w = T_19_WIDTH;
	Textures[20].name = _T_FLOOR; Textures[20].h = _T_FLOOR_HEIGHT; Textures[20].w = _T_FLOOR_WIDTH;
	Textures[21].name = _T_WALL; Textures[21].h = _T_WALL_HEIGHT; Textures[21].w = _T_WALL_WIDTH;
	Textures[22].name = T_ceiling; Textures[22].h = T_CEILING_HEIGHT; Textures[22].w = T_CEILING_WIDTH;

    Mouse.lastX = GLSW / 2;
    Mouse.lastY = GLSH / 2;
    Mouse.first = 1;
    Mouse.sensibilidade = 0.1f; // ajuste conforme desejar
    glutSetCursor(GLUT_CURSOR_NONE);
	EnemyInit(); // Inicializa o inimigo
    

    floorTexture = LoadBMPTexture((ASSETS_PATH + "parede.bmp").c_str());
    loadEnemyAnimationWalk();
	loadEnemyAttackTextures();
    
    glEnable(GL_TEXTURE_2D);
    printf("ID da textura: %u\n", floorTexture);
    
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(GLSW, GLSH);
    glutCreateWindow("");
    glPointSize(pixelScale);
    glutPassiveMotionFunc(mouseMotion);
    gluOrtho2D(0, GLSW, 0, GLSH);
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(KeysDown);
    glutKeyboardUpFunc(KeysUp);
    glutMainLoop();

    return 0;
}
