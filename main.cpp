/**
    Masmorra de Valdur - roguelike com raylib
    versao: 2.0
    Novidades: menu principal, telas "Como jogar", "Itens", "Pontuacao",
    escolha de dificuldade, ranking e modo automatico (computador joga).

    CONTROLES: W A S D movem | Numpad 1-9 (ou setas) atiram | E fala
               1 pocao | 2 bomba | P pausa | ESC sai | F11 tela cheia

    Compilar (Windows, com o instalador da raylib):
      C:\raylib\w64devkit\bin\g++ masmorra.cpp -o masmorra.exe -O2 -IC:\raylib\raylib\src
          -LC:\raylib\raylib\src -lraylib -lopengl32 -lgdi32 -lwinmm

    MUSICA (opcional): musica.mp3 (fases 1 e 2) e boss.mp3 (fase do boss).
    Deixe os .mp3 na pasta do projeto (ou junto do .exe).
*/

#include "raylib.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <ctime>
#include <string>
#include <vector>
#include <algorithm>
#include <random>

using namespace std;

// ============================== CONFIGURACAO ==============================

const int TELA_LARGURA = 1280;
const int TELA_ALTURA = 720;
const int BLOCO = 32;                 // tamanho de cada casa do mapa, em pixels
const float VELOCIDADE_BASE = 150.0f; // velocidade do jogador sem bonus (pixels por segundo)

// O MAPA (paredes, portas, armadilhas) continua sendo uma matriz de blocos.
// Os personagens, tiros e itens tem posicao em pixels (float).
const int MAPA_LARGURA = 96;          // em blocos
const int MAPA_ALTURA = 60;
const int TOTAL_FASES = 3;
const int MAX_INIMIGOS = 70;

// A masmorra e dividida numa grade de "vagas"; cada vaga recebe uma sala.
const int VAGAS_X = 4;
const int VAGAS_Y = 3;
const int TOTAL_SALAS = VAGAS_X * VAGAS_Y;

const char* ARQUIVO_RANKING = "ranking_masmorra.txt";

// ============================= PIXEL ART ==================================
// Cada desenho e uma lista de linhas; cada letra e a cor de um pixel
// ('.' = transparente). As texturas sao montadas a partir disso no inicio.

Color corDaLetra(char letra) {
    switch(letra) {
        case 'k': return Color{20, 18, 28, 255};      // contorno
        case 'w': return Color{240, 240, 235, 255};   // branco
        case 'g': return Color{150, 155, 170, 255};   // cinza
        case 'd': return Color{70, 72, 82, 255};      // cinza escuro
        case 'r': return Color{210, 45, 50, 255};     // vermelho
        case 'o': return Color{245, 140, 40, 255};    // laranja
        case 'O': return Color{190, 110, 70, 255};    // pele de ogro
        case 'y': return Color{252, 222, 70, 255};    // amarelo
        case 'Y': return Color{200, 150, 30, 255};    // dourado escuro
        case 'G': return Color{70, 175, 80, 255};     // verde
        case 'h': return Color{35, 95, 50, 255};      // verde escuro
        case 'l': return Color{150, 220, 110, 255};   // verde claro
        case 'b': return Color{60, 110, 220, 255};    // azul
        case 'B': return Color{35, 50, 115, 255};     // azul escuro
        case 'c': return Color{100, 220, 240, 255};   // ciano
        case 'p': return Color{140, 70, 200, 255};    // roxo
        case 'P': return Color{75, 30, 115, 255};     // roxo escuro
        case 'v': return Color{200, 160, 245, 255};   // lilas
        case 'm': return Color{240, 110, 200, 255};   // rosa
        case 's': return Color{245, 195, 155, 255};   // pele
        case 'n': return Color{140, 88, 45, 255};     // marrom
        case 'N': return Color{85, 52, 28, 255};      // marrom escuro
        case 'e': return Color{232, 226, 205, 255};   // osso
        case 'u': return Color{110, 70, 35, 255};     // botas (ficam verdes com as botas aladas)
        default:  return BLANK;
    }
}

const char* SPRITE_HEROI[] = {
    "................",
    ".....kkkkkk.....",
    "....kggggggk....",
    "....kgwwgggk....",
    "....kkkkkkkk....",
    "....kssssssk....",
    "....kskssksk....",
    "....kssssssk....",
    ".....kkkkkk.....",
    "...kkbbbbbbkk...",
    "..kbbbbbbbbbbk..",
    "..ksbbbbbbbbsk..",
    "...knnnYYnnnk...",
    "....kBBkkBBk....",
    "....kBBk.kBBk...",
    "...kuuuk.kuuuk..", nullptr};

const char* SPRITE_ZUMBI[] = {
    "................",
    "....kkkkkk......",
    "...kGGGGGGk.....",
    "...kGrGGrGk.....",
    "...kGGGGGGk.....",
    "...kGkkkkGk.....",
    "....kGGGGk......",
    "...kPPPPPPkkkkk.",
    "..kPPPPPPPGGGGGk",
    "..kPPhPPPPkkkkk.",
    "..kPPPPPhPk.....",
    "...kPPPPPk......",
    "...knnnnnk......",
    "...khhk.khhk....",
    "...khhk.khhk....",
    "..kkkkk.kkkkk...", nullptr};

const char* SPRITE_MORCEGO_A[] = {
    "k..............k",
    "kk............kk",
    "kpk....kk....kpk",
    "kppk..kppk..kppk",
    "kpppkkpyypkkpppk",
    ".kppppppppppppk.",
    "..kkpppppppppkk.",
    "....kkpwwpkk....",
    "......kkkk......",
    "................", nullptr};

const char* SPRITE_MORCEGO_B[] = {
    "................",
    "................",
    ".......kk.......",
    "......kppk......",
    "..kkkkpyypkkkk..",
    ".kpppppppppppppk",
    "kppppkpppppkpppk",
    "kppk..kpwwpk.kpk",
    "kpk....kkkk...kk",
    "kk.............k", nullptr};

const char* SPRITE_GOBLIN[] = {
    "................",
    "................",
    "......kkkk......",
    ".k...kllllk...k.",
    ".klk.kllllk.klk.",
    "..kllllyllyllk..",
    "...kllllllllk...",
    "....kllwwllk....",
    ".....kkkkkk.....",
    "....knnnnnnk....",
    "...knnnYnnnnkwk.",
    "...klnnnnnnlkgk.",
    "....knnnnnnk.k..",
    "....khhkkhhk....",
    "....khhk.khhk...",
    "...kkkk..kkkk...", nullptr};

const char* SPRITE_ESQUELETO[] = {
    "................",
    ".....kkkkkk.....",
    "....keeeeeek....",
    "....kekeekek....",
    "....keeeeeek....",
    "....kekekekk....",
    ".....kkkkkk.....",
    "......keek...n..",
    "....kkeeeekk.nk.",
    "...keekeekeek.n.",
    "...ke.keek.ekwn.",
    "......keek...n..",
    ".....keeeek..n..",
    ".....ke..ek.....",
    ".....ke..ek.....",
    "....kkk..kkk....", nullptr};

const char* SPRITE_OGRO[] = {
    "..k..........k..",
    "..kek......kek..",
    "...kekkkkkkek...",
    "...kOOOOOOOOk...",
    "...kOyOOOOyOk...",
    "...kOOOkkOOOk...",
    "...kOkwkkwkOk...",
    "..kkOOOOOOOOkk..",
    ".kOOkNNNNNNkOOk.",
    "kOOkNNNNNNNNkOOk",
    "kOOkNNNNNNNNkOOk",
    ".kkkNNYYYYNNkkk.",
    "....kNNNNNNk....",
    "...kOOk..kOOk...",
    "...kOOk..kOOk...",
    "..kkkkk..kkkkk..", nullptr};

const char* SPRITE_LICH[] = {
    "....y.y.y.y.....",
    "....yyyyyyy....c",
    "...keeeeeeek.ccc",
    "...kekkekkek..n.",
    "...keeeeeeek..n.",
    "...kekekekek..n.",
    "..kPkkkkkkkPk.n.",
    ".kPpppppppppPkn.",
    "kPpppvppppvppPkn",
    "kPppppppppppppkn",
    "kPpppppYppppppkn",
    ".kPppppppppppkn.",
    ".kPppppppppppPk.",
    "..kPppppppppPk..",
    "..kPPPPPPPPPPk..",
    "...kkkkkkkkkk...", nullptr};

const char* SPRITE_MAGO[] = {
    "......k.........",
    ".....kpk........",
    "....kpyk........",
    "...kppppk.......",
    "..kppppppk...c..",
    ".kkkkkkkkkk.kck.",
    "...kssssk...kn..",
    "...kskksk...kn..",
    "...kwwwwk...kn..",
    "..kpwwwwpk..kn..",
    ".kppwwwwppk.kn..",
    ".kpppwwpppskkn..",
    ".kppppppppkkn...",
    ".kppppppppk.n...",
    ".kppppppppk.n...",
    "..kkkkkkkk..n...", nullptr};

// Corvo de lado, olhando para a direita (A = asas para cima, B = para baixo).
const char* SPRITE_CORVO_A[] = {
    "..kk..........",
    "..kdk.........",
    "...kdk........",
    "....kdk..kkk..",
    "..kkkddkkdwky.",
    ".kdddddddddkyy",
    "kkddddddddkk..",
    "...kkkkkkk....",
    "....y..y......",
    "..............", nullptr};

const char* SPRITE_CORVO_B[] = {
    "..............",
    "..............",
    "..............",
    ".........kkk..",
    "..kkkkkkkdwky.",
    ".kdddddddddkyy",
    "kkdddddddkk...",
    "..kdddkkk.....",
    "...kdk........",
    "....kk.y..y...", nullptr};

const char* SPRITE_POCAO[] = {
    "....kkkk....",
    "....knnk....",
    "....kwwk....",
    "...kwwwwk...",
    "..kwrrrrwk..",
    ".kwrrrrrrrk.",
    ".krrwrrrrrk.",
    ".krrrrrrrrk.",
    ".krrrrrrrrk.",
    "..krrrrrrk..",
    "...kkkkkk...",
    "............", nullptr};

const char* SPRITE_CORACAO[] = {
    "............",
    "..kk....kk..",
    ".krrk..krrk.",
    "krwrrkkrrrrk",
    "krrrrrrrrrrk",
    "krrrrrrrrrrk",
    ".krrrrrrrrk.",
    "..krrrrrrk..",
    "...krrrrk...",
    "....krrk....",
    ".....kk.....",
    "............", nullptr};

const char* SPRITE_CHAVE[] = {
    "............",
    "............",
    "............",
    ".kkk........",
    "kyyyk.......",
    "ky.ykkkkkkk.",
    "ky.yyyyyyyyk",
    "kyyyk....kyk",
    ".kkk.....kk.",
    "............",
    "............",
    "............", nullptr};

const char* SPRITE_BOMBA[] = {
    ".......y....",
    "......nk....",
    ".....kkk....",
    "...kkkkkkk..",
    "..kddddddk..",
    ".kddwddddddk",
    ".kdwdddddddk",
    ".kdddddddddk",
    ".kdddddddddk",
    "..kdddddddk.",
    "...kkkkkkk..",
    "............", nullptr};

const char* SPRITE_ARCO[] = {
    "..kk........",
    "..knk.w.....",
    "...knkw.....",
    "....knw.....",
    "....knw.....",
    "....knw.....",
    "....knw.....",
    "....knw.....",
    "...knkw.....",
    "..knk.w.....",
    "..kk........",
    "............", nullptr};

const char* SPRITE_CAJADO[] = {
    ".....oyo....",
    "....oyryo...",
    ".....oro....",
    ".....knk....",
    ".....knk....",
    ".....knk....",
    ".....knk....",
    ".....knk....",
    ".....knk....",
    ".....knk....",
    ".....kkk....",
    "............", nullptr};

const char* SPRITE_ARMADURA[] = {
    "............",
    "..kkk..kkk..",
    ".kgggkkgggk.",
    ".kgwgggggdk.",
    ".kgwgggggdk.",
    "..kgwggggk..",
    "..kgwgggdk..",
    "..kgggggdk..",
    "..kddddddk..",
    "..kgggggdk..",
    "...kkkkkk...",
    "............", nullptr};

const char* SPRITE_BOTAS[] = {
    "............",
    "...kkkk.....",
    "...kGGk.....",
    "...kGGk.....",
    "...kGGkwk...",
    "...kGGkwwk..",
    "..kGGGGkk...",
    ".kGGGGGGk...",
    ".kkkkkkkk...",
    "............",
    "............",
    "............", nullptr};

const char* SPRITE_PERGAMINHO[] = {
    "............",
    ".kkkkkkkkkk.",
    "keeeeeeeeeek",
    ".kerrrrrrek.",
    ".keeeeeeeek.",
    ".kerrrrreek.",
    ".keeeeeeeek.",
    ".kerrrrrrek.",
    "keeeeeeeeeek",
    ".kkkkkkkkkk.",
    "............",
    "............", nullptr};

const char* SPRITE_MOEDA[] = {
    "............",
    "....kkkk....",
    "..kkyyyykk..",
    ".kyyYYYYyyk.",
    ".kyYyyyyYyk.",
    "kyyYyYYyYyyk",
    "kyyYyYYyYyyk",
    ".kyYyyyyYyk.",
    ".kyyYYYYyyk.",
    "..kkyyyykk..",
    "....kkkk....",
    "............", nullptr};

const char* SPRITE_BARRIL[] = {
    "..kkkkkkkk..",
    ".knnnnnnnnk.",
    ".kddddddddk.",
    "knnnnnnnnnnk",
    "knnNnnnnNnnk",
    "knnnnrrnnnnk",
    "knnnnrrnnnnk",
    "knnNnnnnNnnk",
    "knnnnnnnnnnk",
    ".kddddddddk.",
    ".knnnnnnnnk.",
    "..kkkkkkkk..", nullptr};

const char* SPRITE_GEMA[] = {
    "...k...",
    "..klk..",
    ".kllGk.",
    "klllGGk",
    ".kGGhk.",
    "..khk..",
    "...k...", nullptr};

const char* SPRITE_FACA[] = {
    ".......w",
    "......wg",
    ".....wg.",
    "....wg..",
    "..kwg...",
    "..nk....",
    ".nn.k...",
    "nn......", nullptr};

// ================================== MAPA ==================================

enum Celula { PAREDE, CHAO, PAREDE_RACHADA, PORTA, BARREIRA, ARMADILHA, BARRIL, SAIDA };

enum TipoSala { SALA_COMUM, SALA_INICIO, SALA_SAIDA, SALA_SECRETA, SALA_ARENA };

struct Sala {
    int x = 0, y = 0, largura = 0, altura = 0;      // em blocos
    TipoSala tipo = SALA_COMUM;
};

struct TemaFase {
    const char* nome;
    Color chao, parede, rejunte;
    const char* historia[4];       // o que o mago conta no inicio da fase
};

const TemaFase TEMAS[TOTAL_FASES] = {
    {"Cripta Esquecida", {58, 60, 72, 255}, {98, 100, 118, 255}, {38, 38, 48, 255}, {
        "Bem-vindo a Cripta de Valdur, guerreiro.",
        "O Lich Rei despertou e encheu a masmorra de mortos-vivos.",
        "Ache a CHAVE para abrir a porta dourada do portal e descer.",
        "Vou teleportar voce. Meu corvo ira junto!"}},
    {"Catacumbas dos Goblins", {74, 60, 44, 255}, {136, 104, 64, 255}, {52, 38, 24, 255}, {
        "Voce chegou as catacumbas. Os goblins ROUBAM itens!",
        "Mate-os para recuperar o que levaram. Cuidado com os espinhos.",
        "Paredes rachadas escondem salas secretas: atire nelas ou use bombas.",
        "A chave abre a porta do portal. Boa sorte!"}},
    {"Covil do Lich Rei", {54, 32, 42, 255}, {116, 42, 54, 255}, {38, 14, 20, 255}, {
        "Este e o covil do Lich Rei. A chave abre a porta da arena.",
        "Ele dispara magias em todas as direcoes e invoca mortos-vivos.",
        "Derrote-o e a masmorra estara livre para sempre!",
        "Vou teleportar voce. A arena sera selada ao entrar!"}}
};

// ============================== DIFICULDADE ===============================
// Valores que mudam com a dificuldade (ver aplicarDificuldade).

int dificuldadeAtual = 2;          // 1 facil, 2 medio, 3 dificil
int vidasIniciais = 2;             // quantas vezes pode morrer
float multVidaInimigo = 1.0f;
float multDanoInimigo = 1.0f;
int inimigosPorSalaMin = 3;
int inimigosPorSalaMax = 5;
int chancePerseguir = 70;          // % de um inimigo que ve o jogador decidir persegui-lo
int chanceDrop = 25;               // % de um inimigo morto deixar um item
int chanceItemSala = 60;           // % de cada sala comum ter itens
int armadilhasPorSala = 2;
float intervaloRespawn = 8.0f;     // segundos entre novos inimigos (farmar experiencia)
float intervaloMagiaBoss = 2.5f;
float multPontos = 1.5f;

void aplicarDificuldade(int nivel) {
    dificuldadeAtual = nivel;

    if(nivel == 1) {
        vidasIniciais = 3;
        multVidaInimigo = 0.8f;
        multDanoInimigo = 0.7f;
        inimigosPorSalaMin = 3;
        inimigosPorSalaMax = 4;
        chancePerseguir = 50;
        chanceDrop = 35;
        chanceItemSala = 75;
        armadilhasPorSala = 1;
        intervaloRespawn = 12.0f;
        intervaloMagiaBoss = 3.0f;
        multPontos = 1.0f;
    }
    else if(nivel == 2) {
        vidasIniciais = 2;
        multVidaInimigo = 1.0f;
        multDanoInimigo = 1.0f;
        inimigosPorSalaMin = 3;
        inimigosPorSalaMax = 5;
        chancePerseguir = 70;
        chanceDrop = 25;
        chanceItemSala = 60;
        armadilhasPorSala = 2;
        intervaloRespawn = 8.0f;
        intervaloMagiaBoss = 2.5f;
        multPontos = 1.5f;
    }
    else {
        vidasIniciais = 1;
        multVidaInimigo = 1.3f;
        multDanoInimigo = 1.3f;
        inimigosPorSalaMin = 4;
        inimigosPorSalaMax = 6;
        chancePerseguir = 90;
        chanceDrop = 15;
        chanceItemSala = 45;
        armadilhasPorSala = 3;
        intervaloRespawn = 6.0f;
        intervaloMagiaBoss = 2.0f;
        multPontos = 2.0f;
    }
}

string nomeDificuldade() {
    if(dificuldadeAtual == 1) return "Facil";
    if(dificuldadeAtual == 2) return "Medio";
    return "Dificil";
}

// ================================= ITENS ==================================

enum TipoItem { ITEM_POCAO, ITEM_CORACAO, ITEM_CHAVE, ITEM_BOMBA, ITEM_ARCO, ITEM_CAJADO,
                ITEM_ARMADURA, ITEM_BOTAS, ITEM_FURIA, ITEM_MOEDA, ITEM_FACA, TOTAL_TIPOS_ITEM };

struct InfoItem {
    const char* nome;
    const char** sprite;
    const char* descricao;
};

const InfoItem ITENS[TOTAL_TIPOS_ITEM] = {
    {"Pocao de vida",       SPRITE_POCAO,      "Mochila (max. 5). Tecla 1 recupera 40% da vida."},
    {"Coracao",             SPRITE_CORACAO,    "Vida maxima +20 e cura total. Fica nas salas secretas."},
    {"Chave",               SPRITE_CHAVE,      "Abre a porta dourada (na fase 3, a da arena)."},
    {"Bomba",               SPRITE_BOMBA,      "Mochila (max. 5). Tecla 2: explode rachaduras e barris."},
    {"Arco",                SPRITE_ARCO,       "Arma (E troca): dano x2, mas 0,75x a velocidade de ataque."},
    {"Cajado de fogo",      SPRITE_CAJADO,     "Arma (E troca): explode com 30% do dano em volta do alvo."},
    {"Armadura de ferro",   SPRITE_ARMADURA,   "Armadura +4. O heroi fica de ferro."},
    {"Botas aladas",        SPRITE_BOTAS,      "Anda 10% mais rapido."},
    {"Pergaminho de furia", SPRITE_PERGAMINHO, "Por 12 s: ataca 75% mais rapido."},
    {"Moeda de ouro",       SPRITE_MOEDA,      "+50 pontos."},
    {"Faca",                SPRITE_FACA,       "Arma inicial (E troca): dano e velocidade normais."}
};

struct Item {
    float x, y;                    // centro, em pixels
    TipoItem tipo;
    bool ativo = true;
};

// ================================ INIMIGOS ================================

enum TipoInimigo { ZUMBI, MORCEGO, GOBLIN, ESQUELETO, OGRO, LICH, TOTAL_TIPOS_INIMIGO };

struct ModeloInimigo {
    const char* nome;
    float largura, altura;         // hitbox em pixels
    int vida, dano, acerto, armadura;
    float velocidade;              // pixels por segundo
    float raioDeteccao;            // pixels
    int xp, pontos;
    bool voa;                      // ignora armadilhas e passa por cima de outros inimigos
};

const ModeloInimigo MODELOS[TOTAL_TIPOS_INIMIGO] = {
    {"Zumbi",     24, 28,   55,  15, 70, 1, VELOCIDADE_BASE * 1.15f, 300,  3,   10, false},
    {"Morcego",   28, 16,   26,  8, 75, 0, VELOCIDADE_BASE * 1.3f,  340,  2,    8, true},
    {"Goblin",    22, 24,   40,  10, 75, 1,  95, 300,  4,   15, false},
    {"Esqueleto", 24, 28,   48,  16, 75, 2,  55, 400,  5,   15, false},
    {"Ogro",      40, 44,  160, 30, 65, 4, VELOCIDADE_BASE,         260, 10,   30, false},
    {"Lich Rei",  64, 72, 2200, 40, 80, 3,  50, 900,  0, 1000, false}
};

struct Inimigo {
    int id = 0;
    TipoInimigo tipo = ZUMBI;
    float x = 0, y = 0;            // canto superior esquerdo da hitbox
    int vida = 1, vidaMaxima = 1;
    float direcaoX = 0, direcaoY = 0;
    double proximoAtaque = 0, proximaDecisao = 0, proximoTiro = 0;
    double piscarAte = 0;
    double proximoDanoArmadilha = 0;
    bool perseguindo = false;
    double perseguirAte = 0;
    double recalcularRota = 0;
    vector<int> rota;
    size_t passoRota = 0;
    int alvoRota = -1;
    float distanciaPassoRota = 0;
    double tempoTravado = 0;
    float patrulhaX = 0, patrulhaY = 0;
    double proximaPatrulha = 0;
    bool miniBoss = false;
    bool invocou = false;          // o boss so invoca ajudantes uma vez
    bool vivo = true;
    bool olhandoEsquerda = false;
    vector<TipoItem> carregando;   // itens roubados (goblin)
};

// ================================ JOGADOR =================================

enum { FORCA, DESTREZA, AGILIDADE, VITALIDADE, RESISTENCIA, TOTAL_ATRIBUTOS };

const char* NOME_ATRIBUTO[TOTAL_ATRIBUTOS] = {"Forca", "Destreza", "Agilidade", "Vitalidade", "Resistencia"};
const char* SIGLA_ATRIBUTO[TOTAL_ATRIBUTOS] = {"FOR", "DES", "AGI", "VIT", "RES"};
const char* EFEITO_ATRIBUTO[TOTAL_ATRIBUTOS] = {
    "+1 de dano", "+5% de chance de critico (dano x2)", "+3% de esquiva e anda mais rapido",
    "+15 de vida maxima", "+2 de armadura"};

// Upgrades da arma: escolhidos nos niveis pares (nos impares, atributos).
enum { RAJADA, REBOTE, MAO_RAPIDA, TOTAL_UPGRADES };

const char* NOME_UPGRADE[TOTAL_UPGRADES] = {"Rajada", "Rebote", "Mao rapida"};
const int MAXIMO_UPGRADE[TOTAL_UPGRADES] = {4, 4, 4};

// Porcentagem de cada upgrade por nivel (indice 0 = nao tem o upgrade).
const int PCT_RAJADA[5] = {0, 65, 75, 85, 95};          // dano do tiro extra em sequencia
const int PCT_REBOTE[5] = {0, 70, 80, 90, 100};         // dano do tiro que rebate
const int PCT_VELOCIDADE[5] = {0, 25, 35, 45, 55};      // ataques mais rapidos

string textoUpgrade(int upgrade, int nivel) {
    if(upgrade == RAJADA) return TextFormat("+1 tiro em sequencia com %d%% do dano", PCT_RAJADA[nivel]);
    if(upgrade == REBOTE) return TextFormat("o tiro rebate num inimigo proximo com %d%% do dano", PCT_REBOTE[nivel]);
    return TextFormat("ataques %d%% mais rapidos", PCT_VELOCIDADE[nivel]);
}

struct Jogador {
    float x = 0, y = 0;            // canto superior esquerdo da hitbox
    float largura = 22, altura = 26;
    double vida = 100;
    int vidas = 3;
    int nivel = 1, xp = 0, xpProximo = 10;
    int pontosAtributo = 0;
    int atributo[TOTAL_ATRIBUTOS] = {1, 1, 1, 1, 1};
    int bonusVida = 0;             // coracoes

    int upgrade[TOTAL_UPGRADES] = {0, 0, 0};
    int upgradesPendentes = 0;     // escolhas de upgrade ainda nao feitas

    TipoItem arma = ITEM_FACA;     // ITEM_FACA, ITEM_ARCO ou ITEM_CAJADO
    bool armaduraFerro = false, botas = false, chave = false;
    int pocoes = 1, bombas = 0;
    double furiaAte = 0;

    double proximoTiro = 0, invulneravelAte = 0, proximaPocao = 0;
    int rajadaRestante = 0, rajadaMira = 0;    // facas da rajada ainda por sair
    double proximaRajada = 0;
    bool olhandoEsquerda = false, andando = false;

    // Estatisticas para a pontuacao.
    float distanciaAndada = 0;
    int movimentos = 0, abates = 0, itensColetados = 0, moedas = 0;
    int vidasUsadas = 0, pontosInimigos = 0;
    int historicoItens[TOTAL_TIPOS_ITEM] = {};
};

// O corvo nao ataca: busca gemas e itens perto do jogador e traz ate ele.
struct Companheiro {
    float x = 0, y = 0;            // centro
    bool olhandoEsquerda = false;
    bool carregando = false;       // esta trazendo algo?
    bool carregaGema = false;      // true = gema (valorGema); false = item (itemCarregado)
    int valorGema = 0;
    TipoItem itemCarregado = ITEM_POCAO;
};

struct Npc {
    float x = 0, y = 0;            // canto superior esquerdo
    float largura = 28, altura = 32;
    bool falou = false;
};

// ============================ OUTRAS ENTIDADES ============================

enum Origem { DO_JOGADOR, DO_INIMIGO };
enum VisualTiro { TIRO_FACA, TIRO_FLECHA, TIRO_FOGO, TIRO_OSSO, TIRO_ORBE };

struct Projetil {
    float x = 0, y = 0;            // centro
    float vx = 0, vy = 0;          // pixels por segundo
    float alcanceRestante = 400;
    int dano = 1, acerto = 100;
    int perfuracoesRestantes = 1;
    bool podeRebater = false;      // upgrade REBOTE (so o primeiro acerto rebate)
    bool explodeAoAcertar = false; // cajado de fogo
    Origem origem = DO_JOGADOR;
    VisualTiro visual = TIRO_FACA;
    bool ativo = true;
    vector<int> atingidos;         // ids ja atingidos (nao acerta o mesmo inimigo 2x)
};

struct Gema {
    float x, y;
    int valor;
    bool ativa = true;
};

struct Bomba {
    float x, y;
    double explodeEm;
};

struct Explosao {
    float x, y, raio;
    double inicio;
};

struct TextoFlutuante {
    float x, y;
    string texto;
    Color cor;
    double inicio;
};

// Tudo o que o jogador (ou o computador) pede em um quadro.
struct Comandos {
    float dx = 0, dy = 0;          // direcao de movimento (-1, 0 ou 1)
    int mira = -1;                 // direcao do tiro (0..7) ou -1
    bool pocao = false, bomba = false, interagir = false, pausar = false;
    int escolha = -1;              // atributo escolhido ao subir de nivel
};

enum Situacao { JOGANDO, FASE_CONCLUIDA, SEM_VIDAS, DESISTIU, VENCEU };

struct Partida {
    // Mapa da fase atual (matriz de blocos)
    unsigned char mapa[MAPA_ALTURA][MAPA_LARGURA];
    unsigned char rachaduras[MAPA_ALTURA][MAPA_LARGURA];   // tiros levados por parede rachada
    bool explorado[MAPA_ALTURA][MAPA_LARGURA];
    bool visivel[MAPA_ALTURA][MAPA_LARGURA];
    Sala salas[TOTAL_SALAS];
    int salaInicio = 0, salaSaida = 0, salaSecreta = -1;

    int fase = 1;
    int fasesConcluidas = 0;
    bool automatico = false;

    Jogador jogador;
    Companheiro companheiro;
    Npc npc;
    vector<Inimigo> inimigos;
    vector<Item> itens;
    vector<Projetil> projeteis;
    vector<Gema> gemas;
    vector<Bomba> bombas;
    vector<Explosao> explosoes;
    vector<TextoFlutuante> textos;

    double relogio = 0;            // tempo de jogo (nao conta pausa nem janelas)
    double proximoRespawn = 0;
    int proximoId = 1;
    bool bossDerrotado = false;
    bool arenaTrancada = false;
    Sala miniSala;
    int portaoMiniX = 0, portaoMiniY = 0;
    double abrirSalaSeguraEm = 0;

    string mensagem;
    double mensagemAte = 0;

    bool pausado = false, dialogo = false;

    // Memoria da IA: alvo atual e alvo ignorado (quando nao consegue acerta-lo).
    int iaAlvo = -1, iaVidaAlvo = 0, iaIgnorado = -1;
    double iaDesde = 0, iaIgnorarAte = 0;
};

struct RegistroRanking {
    string data;
    string jogador;
    string dificuldade;
    string resultado;
    int pontuacao = 0;
    int tempo = 0;
    int nivel = 0;
};

// ============================== UTILIDADES ================================

mt19937 gerador(static_cast<unsigned int>(time(nullptr)));

template <typename T>
void trocar(T& a, T& b) {
    T aux = a;
    a = b;
    b = aux;
}

template <typename T>
T limitar(T valor, T minimo, T maximo) {
    if(valor < minimo) return minimo;
    if(valor > maximo) return maximo;
    return valor;
}

int aleatorio(int minimo, int maximo) {
    if(maximo < minimo) return minimo;
    uniform_int_distribution<int> distribuicao(minimo, maximo);
    return distribuicao(gerador);
}

int aleatorio(int maximo) {
    return aleatorio(0, maximo);
}

float aleatorioReal(float minimo, float maximo) {
    uniform_real_distribution<float> distribuicao(minimo, maximo);
    return distribuicao(gerador);
}

bool sortear(int porcentagem) {
    return aleatorio(1, 100) <= porcentagem;
}

float sinal(float valor) {
    return static_cast<float>((valor > 0) - (valor < 0));
}

float distancia(float x1, float y1, float x2, float y2) {
    return sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
}

string formatarTempo(int segundos) {
    ostringstream texto;
    texto << setfill('0') << setw(2) << segundos / 60 << ':' << setw(2) << segundos % 60;
    return texto.str();
}

// Direcoes do tiro, na ordem da roda: leste, nordeste, norte, ... sudeste.
const float RAIZ_MEIO = 0.70710678f;
const float DIR_X[8] = {1, RAIZ_MEIO, 0, -RAIZ_MEIO, -1, -RAIZ_MEIO, 0, RAIZ_MEIO};
const float DIR_Y[8] = {0, -RAIZ_MEIO, -1, -RAIZ_MEIO, 0, RAIZ_MEIO, 1, RAIZ_MEIO};

// Caixas (hitbox) de cada entidade e seus centros.
Rectangle caixa(const Jogador& j) { return Rectangle{j.x, j.y, j.largura, j.altura}; }
Rectangle caixa(const Inimigo& e) { return Rectangle{e.x, e.y, MODELOS[e.tipo].largura, MODELOS[e.tipo].altura}; }
Rectangle caixa(const Npc& n) { return Rectangle{n.x, n.y, n.largura, n.altura}; }
float centroX(const Rectangle& r) { return r.x + r.width / 2; }
float centroY(const Rectangle& r) { return r.y + r.height / 2; }
float centroX(const Jogador& j) { return j.x + j.largura / 2; }
float centroY(const Jogador& j) { return j.y + j.altura / 2; }
float centroX(const Inimigo& e) { return e.x + MODELOS[e.tipo].largura / 2; }
float centroY(const Inimigo& e) { return e.y + MODELOS[e.tipo].altura / 2; }

Rectangle aumentar(Rectangle r, float margem) {
    return Rectangle{r.x - margem, r.y - margem, r.width + 2 * margem, r.height + 2 * margem};
}

bool sobrepoe(const Rectangle& a, const Rectangle& b) {
    return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height;
}

bool pontoNaCaixa(float x, float y, const Rectangle& r) {
    return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
}

// ================================== SOM ===================================
// Os efeitos sao gerados por codigo (ondas sonoras). A musica de fundo e um
// arquivo .mp3 opcional.

enum Som { SOM_TIRO, SOM_ITEM, SOM_DANO, SOM_NIVEL, SOM_PORTA, SOM_EXPLOSAO,
           SOM_MORTE, SOM_VITORIA, SOM_ACERTO, TOTAL_SONS };

Sound sons[TOTAL_SONS];
bool sonsProntos = false;
Music musica;
bool temMusica = false;

Sound gerarSom(float frequenciaInicial, float frequenciaFinal, int milissegundos, bool ruido, float volume) {
    const int taxa = 22050;
    int amostras = taxa * milissegundos / 1000;
    short* dados = static_cast<short*>(MemAlloc(amostras * sizeof(short)));
    float fase = 0;
    for(int i = 0; i < amostras; i++) {
        float t = static_cast<float>(i) / amostras;
        float frequencia = frequenciaInicial + (frequenciaFinal - frequenciaInicial) * t;
        fase += 2 * PI * frequencia / taxa;
        float onda = ruido ? aleatorioReal(-1, 1) : (sinf(fase) > 0 ? 1.0f : -1.0f);
        dados[i] = static_cast<short>(onda * (1.0f - t) * 9000 * volume);
    }
    Wave wave;
    wave.frameCount = amostras;
    wave.sampleRate = taxa;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = dados;
    Sound som = LoadSoundFromWave(wave);
    UnloadWave(wave);                               // libera 'dados'
    return som;
}

void prepararSons() {
    if(!IsAudioDeviceReady()) return;
    sons[SOM_TIRO]     = gerarSom(900, 500, 45, false, 0.35f);
    sons[SOM_ITEM]     = gerarSom(600, 1300, 120, false, 0.6f);
    sons[SOM_DANO]     = gerarSom(220, 90, 150, false, 0.8f);
    sons[SOM_NIVEL]    = gerarSom(500, 1100, 350, false, 0.7f);
    sons[SOM_PORTA]    = gerarSom(250, 520, 250, false, 0.7f);
    sons[SOM_EXPLOSAO] = gerarSom(0, 0, 350, true, 0.9f);
    sons[SOM_MORTE]    = gerarSom(400, 80, 700, false, 0.8f);
    sons[SOM_VITORIA]  = gerarSom(500, 1600, 700, false, 0.7f);
    sons[SOM_ACERTO]   = gerarSom(300, 200, 40, true, 0.3f);
    sonsProntos = true;
}

void tocarSom(Som som) {
    if(sonsProntos) PlaySound(sons[som]);
}

void pararMusica() {
    if(!temMusica) return;
    StopMusicStream(musica);
    UnloadMusicStream(musica);
    temMusica = false;
}

void tocarMusica(const char* arquivo) {
    pararMusica();
    if(!IsAudioDeviceReady() || !FileExists(arquivo)) return;     // sem arquivo: sem musica
    musica = LoadMusicStream(arquivo);
    if(musica.frameCount == 0) return;
    SetMusicVolume(musica, 0.5f);
    PlayMusicStream(musica);
    temMusica = true;
}

// ============================ MENSAGENS NA TELA ===========================

void avisar(Partida& p, const string& texto) {
    p.mensagem = texto;
    p.mensagemAte = p.relogio + 3.0;
}

void textoFlutuante(Partida& p, float x, float y, const string& texto, Color cor) {
    TextoFlutuante t;
    t.x = x;
    t.y = y;
    t.texto = texto;
    t.cor = cor;
    t.inicio = p.relogio;
    p.textos.push_back(t);
}

// ============================ CONSULTAS AO MAPA ===========================

bool dentroDoMapa(int bx, int by) {
    return bx >= 0 && bx < MAPA_LARGURA && by >= 0 && by < MAPA_ALTURA;
}

Celula celula(const Partida& p, int bx, int by) {
    if(!dentroDoMapa(bx, by)) return PAREDE;
    return static_cast<Celula>(p.mapa[by][bx]);
}

// Bloco que contem um ponto em pixels.
int bloco(float pixels) {
    return static_cast<int>(floorf(pixels / BLOCO));
}

Celula celulaNoPonto(const Partida& p, float x, float y) {
    return celula(p, bloco(x), bloco(y));
}

bool solida(Celula c) {
    return c == PAREDE || c == PAREDE_RACHADA || c == PORTA || c == BARREIRA || c == BARRIL;
}

bool opaca(Celula c) {
    return c == PAREDE || c == PAREDE_RACHADA || c == PORTA;
}

// Nenhum bloco tocado pela caixa e solido?
bool caixaLivre(const Partida& p, const Rectangle& r) {
    for(int by = bloco(r.y); by <= bloco(r.y + r.height - 0.01f); by++)
        for(int bx = bloco(r.x); bx <= bloco(r.x + r.width - 0.01f); bx++)
            if(solida(celula(p, bx, by))) return false;
    return true;
}

bool caixaTocaCelula(const Partida& p, const Rectangle& r, Celula tipo) {
    for(int by = bloco(r.y); by <= bloco(r.y + r.height - 0.01f); by++)
        for(int bx = bloco(r.x); bx <= bloco(r.x + r.width - 0.01f); bx++)
            if(celula(p, bx, by) == tipo) return true;
    return false;
}

// Armadilhas ficam ativas (espinhos para fora) parte do tempo, em ciclos.
bool armadilhaAtiva(const Partida& p, int bx, int by) {
    double ciclo = fmod(p.relogio + (bx / 3 + by / 2) * 0.37, 3.0);
    return ciclo < 1.2;
}

bool caixaTocaArmadilhaAtiva(const Partida& p, const Rectangle& r) {
    Rectangle pes = Rectangle{r.x + 3, r.y + r.height * 0.5f, r.width - 6, r.height * 0.5f};
    for(int by = bloco(pes.y); by <= bloco(pes.y + pes.height - 0.01f); by++)
        for(int bx = bloco(pes.x); bx <= bloco(pes.x + pes.width - 0.01f); bx++)
            if(celula(p, bx, by) == ARMADILHA && armadilhaAtiva(p, bx, by)) return true;
    return false;
}

Rectangle caixaDaSala(const Sala& s) {
    return Rectangle{static_cast<float>(s.x * BLOCO), static_cast<float>(s.y * BLOCO),
                     static_cast<float>(s.largura * BLOCO), static_cast<float>(s.altura * BLOCO)};
}

bool blocoNaSala(const Sala& s, int bx, int by) {
    return bx >= s.x && bx < s.x + s.largura && by >= s.y && by < s.y + s.altura;
}

// Indice da sala que contem o ponto (em pixels), ou -1 (corredor).
int salaDoPonto(const Partida& p, float x, float y) {
    for(int i = 0; i < TOTAL_SALAS; i++)
        if(blocoNaSala(p.salas[i], bloco(x), bloco(y))) return i;
    return -1;
}

// ====================== GERACAO DA MASMORRA (POR FASE) ====================

void preencher(Partida& p, int x, int y, int largura, int altura, Celula tipo) {
    for(int by = y; by < y + altura; by++)
        for(int bx = x; bx < x + largura; bx++)
            if(bx >= 1 && bx < MAPA_LARGURA - 1 && by >= 1 && by < MAPA_ALTURA - 1)
                p.mapa[by][bx] = tipo;
}

void criarSalas(Partida& p) {
    int vagaLargura = (MAPA_LARGURA - 2) / VAGAS_X;
    int vagaAltura = (MAPA_ALTURA - 2) / VAGAS_Y;
    for(int vy = 0; vy < VAGAS_Y; vy++) {
        for(int vx = 0; vx < VAGAS_X; vx++) {
            Sala& s = p.salas[vy * VAGAS_X + vx];
            s.largura = aleatorio(10, vagaLargura - 5);
            s.altura = aleatorio(8, vagaAltura - 5);
            s.x = 1 + vx * vagaLargura + aleatorio(2, vagaLargura - s.largura - 2);
            s.y = 1 + vy * vagaAltura + aleatorio(2, vagaAltura - s.altura - 2);
            s.tipo = SALA_COMUM;
        }
    }
}

// Corredor em L, com 3 blocos de largura, entre os centros de duas salas.
void cavarCorredor(Partida& p, const Sala& a, const Sala& b) {
    int ax = a.x + a.largura / 2, ay = a.y + a.altura / 2;
    int bx = b.x + b.largura / 2, by = b.y + b.altura / 2;
    preencher(p, min(ax, bx) - 1, ay - 1, abs(ax - bx) + 3, 3, CHAO);
    preencher(p, bx - 1, min(ay, by) - 1, 3, abs(ay - by) + 3, CHAO);
}

// Troca os blocos de chao em volta da sala (as entradas dos corredores).
void fecharEntradas(Partida& p, const Sala& s, Celula novo) {
    for(int y = s.y - 1; y <= s.y + s.altura; y++)
        for(int x = s.x - 1; x <= s.x + s.largura; x++) {
            bool borda = y == s.y - 1 || y == s.y + s.altura || x == s.x - 1 || x == s.x + s.largura;
            if(borda && celula(p, x, y) == CHAO) p.mapa[y][x] = novo;
        }
}

// Distancia (em numero de corredores) de uma sala ate as outras, sem
// atravessar as salas 'ignorarA' e 'ignorarB'.
void distanciasEntreSalas(const vector<int> vizinhos[], int origem, int ignorarA, int ignorarB, int distancia[]) {
    for(int i = 0; i < TOTAL_SALAS; i++) distancia[i] = -1;
    vector<int> fila;
    fila.push_back(origem);
    distancia[origem] = 0;
    for(size_t f = 0; f < fila.size(); f++) {
        int atual = fila[f];
        for(int vizinho : vizinhos[atual]) {
            if(distancia[vizinho] != -1 || vizinho == ignorarA || vizinho == ignorarB) continue;
            distancia[vizinho] = distancia[atual] + 1;
            fila.push_back(vizinho);
        }
    }
}

// Centro de um bloco livre aleatorio dentro da sala.
bool pontoLivreNaSala(const Partida& p, const Sala& s, float& x, float& y) {
    for(int tentativa = 0; tentativa < 40; tentativa++) {
        int bx = aleatorio(s.x + 1, s.x + s.largura - 2);
        int by = aleatorio(s.y + 1, s.y + s.altura - 2);
        if(celula(p, bx, by) != CHAO) continue;
        x = bx * BLOCO + BLOCO / 2.0f;
        y = by * BLOCO + BLOCO / 2.0f;
        return true;
    }
    return false;
}

void colocarItem(Partida& p, const Sala& s, TipoItem tipo) {
    Item item;
    if(!pontoLivreNaSala(p, s, item.x, item.y)) return;
    item.tipo = tipo;
    p.itens.push_back(item);
}

TipoItem sortearItemComum(const Jogador& j) {
    int sorteio = aleatorio(1, 100);
    if(sorteio <= 30) return ITEM_POCAO;
    if(sorteio <= 55) return ITEM_MOEDA;
    if(sorteio <= 70) return ITEM_BOMBA;
    if(sorteio <= 80) return ITEM_FURIA;
    // Equipamento: se ja tiver, vira pocao.
    TipoItem equipamento = static_cast<TipoItem>(ITEM_ARCO + aleatorio(0, 3));
    if((equipamento == ITEM_ARMADURA && j.armaduraFerro) || (equipamento == ITEM_BOTAS && j.botas) ||
       (equipamento == j.arma)) return ITEM_POCAO;
    return equipamento;
}

TipoInimigo sortearInimigo(int fase) {
    int s = aleatorio(1, 100);
    if(fase == 1) return s <= 55 ? ZUMBI : (s <= 90 ? MORCEGO : GOBLIN);
    if(fase == 2) return s <= 25 ? ZUMBI : (s <= 50 ? GOBLIN : (s <= 75 ? ESQUELETO : (s <= 90 ? OGRO : MORCEGO)));
    return s <= 30 ? ESQUELETO : (s <= 55 ? OGRO : (s <= 75 ? MORCEGO : (s <= 85 ? GOBLIN : ZUMBI)));
}

bool podeOcuparInimigo(const Partida& p, const Inimigo& inimigo, const Rectangle& r);

// Cria um inimigo em uma posicao livre da sala. Devolve ponteiro para ele (ou nullptr).
Inimigo* criarInimigo(Partida& p, TipoInimigo tipo, const Sala& s) {
    const ModeloInimigo& m = MODELOS[tipo];
    Inimigo novo;
    novo.tipo = tipo;
    novo.id = p.proximoId;
    float fator = multVidaInimigo * (tipo == LICH ? 1.0f : 1.0f + 0.25f * (p.fase - 1));
    novo.vida = novo.vidaMaxima = max(1, static_cast<int>(m.vida * fator));
    Rectangle area = caixaDaSala(s);
    for(int tentativa = 0; tentativa < 30; tentativa++) {
        novo.x = aleatorioReal(area.x + 4, area.x + area.width - m.largura - 4);
        novo.y = aleatorioReal(area.y + 4, area.y + area.height - m.altura - 4);
        if(!podeOcuparInimigo(p, novo, caixa(novo))) continue;
        p.proximoId++;
        p.inimigos.push_back(novo);
        return &p.inimigos.back();
    }
    return nullptr;
}

void gerarMasmorra(Partida& p) {
    // 1) Tudo parede; depois cava salas e corredores.
    for(int y = 0; y < MAPA_ALTURA; y++)
        for(int x = 0; x < MAPA_LARGURA; x++) {
            p.mapa[y][x] = PAREDE;
            p.rachaduras[y][x] = 0;
            p.explorado[y][x] = false;
            p.visivel[y][x] = false;
        }
    p.inimigos.clear();
    p.itens.clear();
    p.projeteis.clear();
    p.gemas.clear();
    p.bombas.clear();
    p.explosoes.clear();
    p.textos.clear();
    p.bossDerrotado = false;
    p.arenaTrancada = false;
    p.abrirSalaSeguraEm = 0;

    criarSalas(p);

    // 2) Arvore de corredores (busca em profundidade aleatoria pelas vagas).
    vector<int> vizinhos[TOTAL_SALAS];
    vector<pair<int, int>> ligacoes;
    bool visitada[TOTAL_SALAS] = {false};
    vector<int> pilha;
    int raiz = aleatorio(0, TOTAL_SALAS - 1);
    pilha.push_back(raiz);
    visitada[raiz] = true;
    while(!pilha.empty()) {
        int atual = pilha.back();
        int vx = atual % VAGAS_X, vy = atual / VAGAS_X;
        vector<int> opcoes;
        if(vx > 0 && !visitada[atual - 1]) opcoes.push_back(atual - 1);
        if(vx < VAGAS_X - 1 && !visitada[atual + 1]) opcoes.push_back(atual + 1);
        if(vy > 0 && !visitada[atual - VAGAS_X]) opcoes.push_back(atual - VAGAS_X);
        if(vy < VAGAS_Y - 1 && !visitada[atual + VAGAS_X]) opcoes.push_back(atual + VAGAS_X);
        if(opcoes.empty()) {
            pilha.pop_back();
            continue;
        }
        int proxima = opcoes[aleatorio(0, static_cast<int>(opcoes.size()) - 1)];
        visitada[proxima] = true;
        ligacoes.push_back(make_pair(atual, proxima));
        vizinhos[atual].push_back(proxima);
        vizinhos[proxima].push_back(atual);
        pilha.push_back(proxima);
    }

    // 3) Papeis das salas: inicio, saida (a mais distante) e secreta (uma ponta).
    p.salaInicio = aleatorio(0, TOTAL_SALAS - 1);
    int distancia[TOTAL_SALAS];
    distanciasEntreSalas(vizinhos, p.salaInicio, -1, -1, distancia);
    p.salaSaida = p.salaInicio;
    for(int i = 0; i < TOTAL_SALAS; i++)
        if(distancia[i] > distancia[p.salaSaida]) p.salaSaida = i;

    p.salaSecreta = -1;
    for(int i = 0; i < TOTAL_SALAS; i++)
        if(vizinhos[i].size() == 1 && i != p.salaInicio && i != p.salaSaida && sortear(80)) {
            p.salaSecreta = i;
            break;
        }

    // A arena do boss ocupa a vaga inteira.
    if(p.fase == TOTAL_FASES) {
        Sala& arena = p.salas[p.salaSaida];
        int vagaLargura = (MAPA_LARGURA - 2) / VAGAS_X, vagaAltura = (MAPA_ALTURA - 2) / VAGAS_Y;
        arena.largura = vagaLargura - 4;
        arena.altura = vagaAltura - 4;
        arena.x = 1 + (p.salaSaida % VAGAS_X) * vagaLargura + 2;
        arena.y = 1 + (p.salaSaida / VAGAS_X) * vagaAltura + 2;
    }
    for(int i = 0; i < TOTAL_SALAS; i++) {
        const Sala& s = p.salas[i];
        preencher(p, s.x, s.y, s.largura, s.altura, CHAO);
    }

    // Alguns corredores extras criam caminhos alternativos (nunca na sala secreta).
    for(int extra = 0; extra < 3; extra++) {
        int a = aleatorio(0, TOTAL_SALAS - 1);
        int b = (a % VAGAS_X < VAGAS_X - 1) ? a + 1 : a - 1;
        if(a == p.salaSecreta || b == p.salaSecreta) continue;
        if(find(vizinhos[a].begin(), vizinhos[a].end(), b) != vizinhos[a].end()) continue;
        ligacoes.push_back(make_pair(a, b));
        vizinhos[a].push_back(b);
        vizinhos[b].push_back(a);
    }
    for(const pair<int, int>& l : ligacoes) cavarCorredor(p, p.salas[l.first], p.salas[l.second]);

    p.salas[p.salaInicio].tipo = SALA_INICIO;
    p.salas[p.salaSaida].tipo = (p.fase == TOTAL_FASES) ? SALA_ARENA : SALA_SAIDA;
    if(p.salaSecreta >= 0) p.salas[p.salaSecreta].tipo = SALA_SECRETA;

    // 4) Entradas: barreira magica no inicio, porta trancada na saida,
    //    parede rachada escondendo a sala secreta.
    fecharEntradas(p, p.salas[p.salaInicio], BARREIRA);
    fecharEntradas(p, p.salas[p.salaSaida], PORTA);
    if(p.salaSecreta >= 0) fecharEntradas(p, p.salas[p.salaSecreta], PAREDE_RACHADA);

    const Sala& saida = p.salas[p.salaSaida];
    if(p.fase < TOTAL_FASES)
        preencher(p, saida.x + saida.largura / 2 - 1, saida.y + saida.altura / 2 - 1, 2, 2, SAIDA);

    // 5) Armadilhas e barris nas salas comuns.
    for(int i = 0; i < TOTAL_SALAS; i++) {
        const Sala& s = p.salas[i];
        if(s.tipo != SALA_COMUM) continue;
        for(int k = 0; k < armadilhasPorSala + p.fase - 1; k++) {
            int largura = aleatorio(1, 3), altura = aleatorio(1, 2);
            int x = aleatorio(s.x + 1, s.x + s.largura - largura - 1);
            int y = aleatorio(s.y + 1, s.y + s.altura - altura - 1);
            preencher(p, x, y, largura, altura, ARMADILHA);
        }
        for(int k = aleatorio(0, 2); k > 0; k--) {
            int x = aleatorio(s.x + 2, s.x + s.largura - 3);
            int y = aleatorio(s.y + 2, s.y + s.altura - 3);
            if(celula(p, x, y) == CHAO) p.mapa[y][x] = BARRIL;
        }
    }

    // 6) Jogador, companheiro e mago na sala inicial.
    const Sala& inicio = p.salas[p.salaInicio];
    Rectangle areaInicio = caixaDaSala(inicio);
    p.jogador.x = centroX(areaInicio) - p.jogador.largura / 2;
    p.jogador.y = centroY(areaInicio) - p.jogador.altura / 2 + BLOCO;
    p.companheiro.x = centroX(p.jogador) - 40;
    p.companheiro.y = centroY(p.jogador) - 20;
    p.npc.x = areaInicio.x + BLOCO * 1.5f;
    p.npc.y = areaInicio.y + BLOCO;
    p.npc.falou = false;
    // Comeca ao lado do mago, pronto para conversar.
    p.jogador.x = p.npc.x + p.npc.largura + 12;
    p.jogador.y = p.npc.y;
    p.companheiro.x = centroX(p.jogador) - 40;
    p.companheiro.y = centroY(p.jogador) - 20;

    // 7) Itens: chave numa sala alcancavel sem passar pela saida; tesouro na secreta.
    int alcance[TOTAL_SALAS];
    distanciasEntreSalas(vizinhos, p.salaInicio, p.salaSaida, p.salaSecreta, alcance);
    // Mini sala independente dentro do canto inferior direito da sala do mago.
    // Interior 3x3, paredes reais e uma unica entrada voltada para o centro.
    p.miniSala = Sala{};
    p.miniSala.x = inicio.x + inicio.largura - 5;
    p.miniSala.y = inicio.y + inicio.altura - 5;
    p.miniSala.largura = 3;
    p.miniSala.altura = 3;
    const Sala& chegada = p.miniSala;
    preencher(p, chegada.x - 1, chegada.y - 1, 5, 5, PAREDE);
    preencher(p, chegada.x, chegada.y, 3, 3, CHAO);
    p.portaoMiniX = chegada.x - 1;
    p.portaoMiniY = chegada.y + 1;
    p.mapa[p.portaoMiniY][p.portaoMiniX] = BARREIRA;
    int salaChave = p.salaInicio;
    for(int i = 0; i < TOTAL_SALAS; i++)
        if(alcance[i] > alcance[salaChave] && i != p.salaSaida && i != p.salaSecreta) salaChave = i;
    if(salaChave == p.salaInicio) {
        p.itens.push_back(Item{(inicio.x + 1.5f) * BLOCO, (inicio.y + 3.5f) * BLOCO, ITEM_CHAVE, true});
    } else colocarItem(p, p.salas[salaChave], ITEM_CHAVE);

    for(int i = 0; i < TOTAL_SALAS; i++) {
        const Sala& s = p.salas[i];
        if(s.tipo == SALA_COMUM && sortear(chanceItemSala)) {
            int quantidade = aleatorio(1, 2);
            for(int k = 0; k < quantidade; k++) colocarItem(p, s, sortearItemComum(p.jogador));
        }
    }
    if(p.salaSecreta >= 0) {
        const Sala& s = p.salas[p.salaSecreta];
        colocarItem(p, s, ITEM_CORACAO);
        colocarItem(p, s, ITEM_MOEDA);
        colocarItem(p, s, ITEM_MOEDA);
        colocarItem(p, s, ITEM_POCAO);
    }

    // 8) Inimigos aleatorios nas salas comuns (e o boss na arena).
    for(int i = 0; i < TOTAL_SALAS; i++) {
        const Sala& s = p.salas[i];
        if(s.tipo != SALA_COMUM) continue;
        int quantidade = aleatorio(inimigosPorSalaMin, inimigosPorSalaMax) + (p.fase - 1);
        for(int k = 0; k < quantidade; k++) criarInimigo(p, sortearInimigo(p.fase), s);
    }
    // Um guardiao especial por fase, em uma sala comum acessivel.
    int salaMini = -1;
    for(int i = 0; i < TOTAL_SALAS; i++)
        if(p.salas[i].tipo == SALA_COMUM && alcance[i] >= 0 &&
           (salaMini < 0 || alcance[i] > alcance[salaMini])) salaMini = i;
    if(salaMini >= 0) {
        TipoInimigo tipo = p.fase == 1 ? ZUMBI : (p.fase == 2 ? OGRO : ESQUELETO);
        Inimigo* mini = criarInimigo(p, tipo, p.salas[salaMini]);
        if(mini) {
            mini->miniBoss = true;
            mini->vida = mini->vidaMaxima = static_cast<int>((180 + 100 * p.fase) * multVidaInimigo);
        }
    }
    if(p.fase == TOTAL_FASES) {
        Inimigo* boss = criarInimigo(p, LICH, saida);
        if(boss != nullptr) boss->proximoTiro = p.relogio + 3.0;
        criarInimigo(p, ESQUELETO, saida);
    }
    p.proximoRespawn = p.relogio + intervaloRespawn;
}

// ================================ VISAO ===================================
// O mapa comeca escuro. A cada quadro marca como visivel o que o jogador
// enxerga: a sala inteira em que ele esta e um raio com linha de visao.

bool linhaDeVisao(const Partida& p, int x0, int y0, int x1, int y1) {
    int passos = max(abs(x1 - x0), abs(y1 - y0));
    for(int k = 1; k < passos; k++) {
        int x = x0 + (x1 - x0) * k / passos;
        int y = y0 + (y1 - y0) * k / passos;
        if(opaca(celula(p, x, y))) return false;
    }
    return true;
}

bool linhaDeVisaoPixels(const Partida& p, float x0, float y0, float x1, float y1) {
    return linhaDeVisao(p, bloco(x0), bloco(y0), bloco(x1), bloco(y1));
}

void marcarVisivel(Partida& p, int bx, int by) {
    if(!dentroDoMapa(bx, by)) return;
    p.visivel[by][bx] = true;
    p.explorado[by][bx] = true;
}

void atualizarVisao(Partida& p) {
    for(int y = 0; y < MAPA_ALTURA; y++)
        for(int x = 0; x < MAPA_LARGURA; x++)
            p.visivel[y][x] = false;

    int cx = bloco(centroX(p.jogador)), cy = bloco(centroY(p.jogador));

    int sala = salaDoPonto(p, centroX(p.jogador), centroY(p.jogador));
    if(sala >= 0) {
        const Sala& s = p.salas[sala];
        for(int y = s.y - 1; y <= s.y + s.altura; y++)
            for(int x = s.x - 1; x <= s.x + s.largura; x++)
                marcarVisivel(p, x, y);
    }

    const int RAIO = 9;
    for(int dy = -RAIO; dy <= RAIO; dy++)
        for(int dx = -RAIO; dx <= RAIO; dx++)
            if(dx * dx + dy * dy <= RAIO * RAIO && linhaDeVisao(p, cx, cy, cx + dx, cy + dy))
                marcarVisivel(p, cx + dx, cy + dy);
}

bool pontoVisivel(const Partida& p, float x, float y) {
    int bx = bloco(x), by = bloco(y);
    return dentroDoMapa(bx, by) && p.visivel[by][bx];
}

bool caixaVisivel(const Partida& p, const Rectangle& r) {
    return pontoVisivel(p, r.x, r.y) || pontoVisivel(p, r.x + r.width, r.y) ||
           pontoVisivel(p, r.x, r.y + r.height) || pontoVisivel(p, r.x + r.width, r.y + r.height) ||
           pontoVisivel(p, centroX(r), centroY(r));
}

bool inimigoVisivel(const Partida& p, const Inimigo& e) {
    return caixaVisivel(p, caixa(e));
}

// =========================== ATRIBUTOS DO JOGADOR =========================
// Os atributos (distribuidos ao subir de nivel) e os itens definem os numeros
// usados no combate e no movimento.

int vidaMaxima(const Jogador& j) {
    return 60 + 15 * j.atributo[VITALIDADE] + j.bonusVida;
}

bool emFuria(const Partida& p) {
    return p.relogio < p.jogador.furiaAte;
}

int danoJogador(const Partida& p) {
    const Jogador& j = p.jogador;
    int dano = 8 + j.atributo[FORCA];
    if(j.arma == ITEM_ARCO) dano *= 2;                     // arco: dobro de dano
    return dano;
}

int chanceCritico(const Jogador& j) {
    return min(60, 5 * j.atributo[DESTREZA]);
}

int esquivaJogador(const Jogador& j) {
    return min(50, 3 * j.atributo[AGILIDADE]);
}

int armaduraJogador(const Jogador& j) {
    return 2 * j.atributo[RESISTENCIA] + (j.armaduraFerro ? 4 : 0);
}

float velocidadeJogador(const Jogador& j) {                // pixels por segundo
    float v = VELOCIDADE_BASE * min(1.5f, 1.0f + 0.04f * (j.atributo[AGILIDADE] - 1));
    return j.botas ? v * 1.10f : v;
}

double intervaloTiro(const Partida& p) {
    double intervalo = 0.65 / (1.0 + PCT_VELOCIDADE[p.jogador.upgrade[MAO_RAPIDA]] / 100.0);
    if(p.jogador.arma == ITEM_ARCO) intervalo /= 0.75;         // arco: 0,75x a velocidade de ataque
    return emFuria(p) ? intervalo / 1.75 : intervalo;       // furia: 75% mais rapido
}

// ================================ COMBATE =================================
// Sistema de batalha: os ataques dos inimigos testam o ACERTO deles contra a
// ESQUIVA do jogador. Os inimigos NAO esquivam: os ataques do jogador sempre
// acertam e podem ser criticos. O dano (com variacao) e reduzido pela ARMADURA.

bool testarAcerto(int acerto, int esquiva) {
    return sortear(limitar(acerto - esquiva, 5, 95));
}

int calcularDano(int danoBruto, int armadura) {
    int dano = danoBruto * aleatorio(85, 115) / 100 - armadura;
    return max(1, dano);
}

void soltarItem(Partida& p, float x, float y, TipoItem tipo) {
    Item item;
    item.x = x;
    item.y = y;
    item.tipo = tipo;
    p.itens.push_back(item);
}

void matarInimigo(Partida& p, Inimigo& alvo) {
    const ModeloInimigo& m = MODELOS[alvo.tipo];
    alvo.vivo = false;
    p.jogador.abates++;
    p.jogador.pontosInimigos += m.pontos;

    float cx = centroX(alvo), cy = centroY(alvo);
    if(m.xp > 0) {
        Gema gema;
        gema.x = cx;
        gema.y = cy;
        gema.valor = m.xp;
        p.gemas.push_back(gema);
    }
    // Devolve o que o goblin roubou.
    for(size_t k = 0; k < alvo.carregando.size(); k++)
        soltarItem(p, cx - 16 + 16.0f * k, cy - 10, alvo.carregando[k]);
    alvo.carregando.clear();

    if(alvo.tipo != LICH && sortear(chanceDrop))
        soltarItem(p, cx + 14, cy, sortearItemComum(p.jogador));

    if(alvo.miniBoss) {
        p.jogador.pontosInimigos += 250;
        Gema premio; premio.x = cx; premio.y = cy; premio.valor = 25 + 10 * p.fase;
        p.gemas.push_back(premio);
        soltarItem(p, cx, cy, ITEM_POCAO);
        soltarItem(p, cx + 12, cy, ITEM_MOEDA);
        avisar(p, "Mini-boss derrotado! Recompensa liberada.");
    }
    if(alvo.tipo == LICH) {
        p.bossDerrotado = true;
        avisar(p, "O Lich Rei foi derrotado!");
    }
}

// Ataque contra um inimigo (sempre acerta). 'critico' dobra o dano.
void atacarInimigo(Partida& p, Inimigo& alvo, int danoBruto, bool critico = false) {
    if(!alvo.vivo) return;
    const ModeloInimigo& m = MODELOS[alvo.tipo];
    int dano = calcularDano(critico ? danoBruto * 2 : danoBruto, m.armadura);
    alvo.vida -= dano;
    alvo.piscarAte = p.relogio + 0.1;
    if(critico) textoFlutuante(p, centroX(alvo), alvo.y - 6, to_string(dano) + "!", Color{255, 120, 40, 255});
    else textoFlutuante(p, centroX(alvo), alvo.y - 6, to_string(dano), Color{255, 230, 80, 255});
    tocarSom(SOM_ACERTO);
    if(alvo.vida <= 0) matarInimigo(p, alvo);
}

void atacarJogador(Partida& p, int danoBruto, int acerto, bool podeEsquivar) {
    Jogador& j = p.jogador;
    if(p.relogio < j.invulneravelAte) return;
    if(podeEsquivar && !testarAcerto(acerto, esquivaJogador(j))) {
        textoFlutuante(p, centroX(j), j.y - 6, "esquivou", Color{120, 230, 255, 255});
        j.invulneravelAte = p.relogio + 0.25;
        return;
    }
    int bruto = static_cast<int>(danoBruto * multDanoInimigo);
    int dano = calcularDano(bruto, armaduraJogador(j));
    j.vida -= dano;
    j.invulneravelAte = p.relogio + 0.5;
    textoFlutuante(p, centroX(j), j.y - 6, "-" + to_string(dano), Color{255, 70, 70, 255});
    tocarSom(SOM_DANO);
}

// ============================== EXPLOSOES =================================

// Explosao com centro (cx, cy) e raio em pixels. Quebra paredes rachadas,
// fere todos e faz explodir os barris do raio - que chamam esta mesma
// funcao (RECURSAO).
void explodir(Partida& p, float cx, float cy, float raio) {
    Explosao e;
    e.x = cx;
    e.y = cy;
    e.raio = raio;
    e.inicio = p.relogio;
    p.explosoes.push_back(e);
    tocarSom(SOM_EXPLOSAO);

    vector<pair<int, int>> barris;
    int alcance = static_cast<int>(raio / BLOCO) + 1;
    for(int by = bloco(cy) - alcance; by <= bloco(cy) + alcance; by++)
        for(int bx = bloco(cx) - alcance; bx <= bloco(cx) + alcance; bx++) {
            if(!dentroDoMapa(bx, by)) continue;
            if(distancia(cx, cy, bx * BLOCO + BLOCO / 2.0f, by * BLOCO + BLOCO / 2.0f) > raio) continue;
            if(p.mapa[by][bx] == PAREDE_RACHADA) {
                p.mapa[by][bx] = CHAO;
                avisar(p, "Uma parede rachada desmoronou!");
            }
            else if(p.mapa[by][bx] == BARRIL) {
                p.mapa[by][bx] = CHAO;                 // tira antes, para nao explodir de novo
                barris.push_back(make_pair(bx, by));
            }
        }

    for(Inimigo& inimigo : p.inimigos) {
        if(!inimigo.vivo) continue;
        if(distancia(cx, cy, centroX(inimigo), centroY(inimigo)) <= raio + MODELOS[inimigo.tipo].largura / 2)
            atacarInimigo(p, inimigo, 35);
    }
    Jogador& j = p.jogador;
    if(distancia(cx, cy, centroX(j), centroY(j)) <= raio + 8)
        atacarJogador(p, 20, 100, false);

    for(const pair<int, int>& b : barris)
        explodir(p, b.first * BLOCO + BLOCO / 2.0f, b.second * BLOCO + BLOCO / 2.0f, 80);
}

// Explosao do cajado de fogo: fere os OUTROS inimigos em volta do alvo com
// 30% do dano do tiro. Nao quebra paredes nem fere o jogador.
void explosaoDeFogo(Partida& p, float cx, float cy, int danoTiro, int idAlvo) {
    const float RAIO = 60;
    Explosao e;
    e.x = cx;
    e.y = cy;
    e.raio = RAIO;
    e.inicio = p.relogio;
    p.explosoes.push_back(e);
    int dano = max(1, danoTiro * 30 / 100);
    for(Inimigo& outro : p.inimigos) {
        if(!outro.vivo || outro.id == idAlvo) continue;
        if(distancia(cx, cy, centroX(outro), centroY(outro)) <= RAIO + MODELOS[outro.tipo].largura / 2)
            atacarInimigo(p, outro, dano);
    }
}

// ================================= ITENS ==================================

Rectangle caixa(const Item& item) {
    return Rectangle{item.x - 10, item.y - 10, 20, 20};
}

// Ponteiro para o primeiro item ativo que encosta na caixa (ou nullptr).
Item* itemNaCaixa(Partida& p, const Rectangle& r) {
    for(Item& item : p.itens)
        if(item.ativo && sobrepoe(caixa(item), r)) return &item;
    return nullptr;
}

// Aplica o efeito de um item pego. Devolve false se nao deu para pegar.
bool pegarItem(Partida& p, TipoItem tipo) {
    Jogador& j = p.jogador;
    switch(tipo) {
        case ITEM_POCAO:   if(j.pocoes >= 5) return false; j.pocoes++; break;
        case ITEM_CORACAO: j.bonusVida += 20; j.vida = vidaMaxima(j); break;
        case ITEM_CHAVE:   j.chave = true; break;
        case ITEM_BOMBA:   if(j.bombas >= 5) return false; j.bombas++; break;
        case ITEM_FACA:
        case ITEM_ARCO:
        case ITEM_CAJADO:  j.arma = tipo; break;
        case ITEM_ARMADURA:  j.armaduraFerro = true; break;
        case ITEM_BOTAS:   j.botas = true; break;
        case ITEM_FURIA:   j.furiaAte = p.relogio + 12; break;
        case ITEM_MOEDA:   j.moedas++; break;
        default: break;
    }
    j.itensColetados++;
    j.historicoItens[tipo]++;
    avisar(p, string("Voce pegou: ") + ITENS[tipo].nome);
    tocarSom(SOM_ITEM);
    return true;
}

bool ehArma(TipoItem tipo) {
    return tipo == ITEM_FACA || tipo == ITEM_ARCO || tipo == ITEM_CAJADO;
}

// Armas nao sao pegas automaticamente: o jogador troca com E.
void coletarItens(Partida& p) {
    Rectangle r = caixa(p.jogador);
    for(Item& item : p.itens)
        if(item.ativo && !ehArma(item.tipo) && sobrepoe(caixa(item), r))
            if(pegarItem(p, item.tipo)) item.ativo = false;
}

// Indice da arma no chao embaixo do jogador, ou -1.
int armaSobJogador(const Partida& p) {
    Rectangle r = caixa(p.jogador);
    for(size_t k = 0; k < p.itens.size(); k++) {
        const Item& item = p.itens[k];
        if(item.ativo && ehArma(item.tipo) && sobrepoe(caixa(item), r)) return static_cast<int>(k);
    }
    return -1;
}

// Troca a arma da mao pela do chao: a antiga fica no chao, no lugar da nova,
// e da para trocar de volta.
void trocarArma(Partida& p) {
    int k = armaSobJogador(p);
    if(k < 0) return;
    Jogador& j = p.jogador;
    trocar(j.arma, p.itens[k].tipo);
    if(j.historicoItens[j.arma] == 0) { j.historicoItens[j.arma]++; j.itensColetados++; }
    j.rajadaRestante = 0;
    avisar(p, string("Agora voce usa: ") + ITENS[j.arma].nome);
    tocarSom(SOM_ITEM);
}

void usarPocao(Partida& p) {
    Jogador& j = p.jogador;
    if(j.pocoes <= 0 || p.relogio < j.proximaPocao) return;
    if(j.vida >= vidaMaxima(j)) {
        avisar(p, "Sua vida ja esta cheia.");
        return;
    }
    j.pocoes--;
    j.vida = min(static_cast<double>(vidaMaxima(j)), j.vida + vidaMaxima(j) * 0.4);
    j.proximaPocao = p.relogio + 1.0;
    textoFlutuante(p, centroX(j), j.y - 6, "+vida", Color{110, 240, 120, 255});
    tocarSom(SOM_ITEM);
}

void soltarBomba(Partida& p) {
    Jogador& j = p.jogador;
    if(j.bombas <= 0) return;
    j.bombas--;
    Bomba b;
    b.x = centroX(j);
    b.y = centroY(j);
    b.explodeEm = p.relogio + 1.5;
    p.bombas.push_back(b);
    avisar(p, "Bomba! Afaste-se!");
}

void atualizarBombas(Partida& p) {
    for(size_t k = 0; k < p.bombas.size(); k++) {
        if(p.relogio >= p.bombas[k].explodeEm) {
            Bomba b = p.bombas[k];
            p.bombas.erase(p.bombas.begin() + k);
            k--;
            explodir(p, b.x, b.y, 110);
        }
    }
}

void abrirPortas(Partida& p) {
    for(int y = 0; y < MAPA_ALTURA; y++)
        for(int x = 0; x < MAPA_LARGURA; x++)
            if(p.mapa[y][x] == PORTA) p.mapa[y][x] = CHAO;
    p.jogador.chave = false;
    avisar(p, p.fase == TOTAL_FASES ? "A porta da arena se abriu..." : "A porta se abriu! Entre no portal.");
    tocarSom(SOM_PORTA);
}

// ================================ JOGADOR =================================

// Move o jogador 'dx' pixels na horizontal e 'dy' na vertical, um eixo de
// cada vez. Se bater, chega o mais perto possivel da parede.
void moverJogador(Partida& p, float dx, float dy) {
    Jogador& j = p.jogador;
    float eixos[2] = {dx, dy};
    for(int eixo = 0; eixo < 2; eixo++) {
        float passo = eixos[eixo];
        if(passo == 0) continue;
        Rectangle destino = caixa(j);
        if(eixo == 0) destino.x += passo;
        else destino.y += passo;
        if(caixaLivre(p, destino)) {
            if(eixo == 0) j.x += passo;
            else j.y += passo;
            j.distanciaAndada += fabsf(passo);
            continue;
        }
        if(j.chave && caixaTocaCelula(p, destino, PORTA)) abrirPortas(p);
        // Encosta: anda de 1 em 1 pixel ate a parede.
        float s = sinal(passo);
        for(int k = 0; k < static_cast<int>(fabsf(passo)); k++) {
            Rectangle teste = caixa(j);
            if(eixo == 0) teste.x += s;
            else teste.y += s;
            if(!caixaLivre(p, teste)) break;
            if(eixo == 0) j.x += s;
            else j.y += s;
        }
    }
    // Cada 16 pixels andados contam como 1 movimento (pontuacao).
    j.movimentos = static_cast<int>(j.distanciaAndada / 16);
}

// Cria um tiro que sai de (x, y) no 'angulo' (em radianos).
void criarProjetilAngulo(Partida& p, float x, float y, float angulo, Origem origem, int dano, int acerto,
                         int perfuracao, float alcance, float velocidade, VisualTiro visual) {
    Projetil tiro;
    tiro.x = x;
    tiro.y = y;
    tiro.vx = cosf(angulo) * velocidade;
    tiro.vy = sinf(angulo) * velocidade;
    tiro.origem = origem;
    tiro.dano = dano;
    tiro.acerto = acerto;
    tiro.perfuracoesRestantes = perfuracao;
    tiro.alcanceRestante = alcance;
    tiro.visual = visual;
    p.projeteis.push_back(tiro);
}

// Cria um tiro numa das 8 direcoes (0..7).
void criarProjetil(Partida& p, float x, float y, int direcao, Origem origem, int dano, int acerto,
                   int perfuracao, float alcance, float velocidade, VisualTiro visual) {
    criarProjetilAngulo(p, x, y, atan2f(DIR_Y[direcao], DIR_X[direcao]), origem, dano, acerto,
                        perfuracao, alcance, velocidade, visual);
}

// Um tiro da arma da mao na direcao 'mira', com 'porcentagem' do dano.
void lancarTiro(Partida& p, int mira, int porcentagem) {
    Jogador& j = p.jogador;
    VisualTiro visual = (j.arma == ITEM_ARCO) ? TIRO_FLECHA : (j.arma == ITEM_CAJADO ? TIRO_FOGO : TIRO_FACA);
    int dano = max(1, danoJogador(p) * porcentagem / 100);
    criarProjetil(p, centroX(j), centroY(j), mira, DO_JOGADOR, dano, 100, 1, 420, 520, visual);
    Projetil& tiro = p.projeteis.back();
    tiro.podeRebater = true;
    tiro.explodeAoAcertar = (j.arma == ITEM_CAJADO);
    tocarSom(SOM_TIRO);
}

// Mira precisa da CPU, sem alterar dano, alcance ou intervalo da arma.
bool atirarCPU(Partida& p) {
    Jogador& j = p.jogador;
    if(p.relogio < j.proximoTiro) return false;
    const Inimigo* alvo = nullptr;
    float menor = 410;
    for(const Inimigo& e : p.inimigos) {
        if(!e.vivo || !inimigoVisivel(p, e)) continue;
        float d = distancia(centroX(j), centroY(j), centroX(e), centroY(e));
        if(d < menor && linhaDeVisaoPixels(p, centroX(j), centroY(j), centroX(e), centroY(e))) {
            menor = d; alvo = &e;
        }
    }
    if(!alvo) return false;
    float angulo = atan2f(centroY(*alvo)-centroY(j), centroX(*alvo)-centroX(j));
    VisualTiro visual = j.arma == ITEM_ARCO ? TIRO_FLECHA : (j.arma == ITEM_CAJADO ? TIRO_FOGO : TIRO_FACA);
    criarProjetilAngulo(p, centroX(j), centroY(j), angulo, DO_JOGADOR, danoJogador(p), 100, 1, 420, 520, visual);
    p.projeteis.back().podeRebater = true;
    p.projeteis.back().explodeAoAcertar = j.arma == ITEM_CAJADO;
    j.proximoTiro = p.relogio + intervaloTiro(p);
    j.olhandoEsquerda = centroX(*alvo) < centroX(j);
    tocarSom(SOM_TIRO);
    return true;
}

void atirarJogador(Partida& p, int mira) {
    Jogador& j = p.jogador;
    // RAJADA: um tiro extra sai logo depois, na mesma direcao, com menos dano.
    if(j.rajadaRestante > 0 && p.relogio >= j.proximaRajada) {
        lancarTiro(p, j.rajadaMira, PCT_RAJADA[j.upgrade[RAJADA]]);
        j.rajadaRestante--;
    }
    if(mira < 0 || p.relogio < j.proximoTiro) return;

    lancarTiro(p, mira, 100);
    j.rajadaMira = mira;
    j.rajadaRestante = (j.upgrade[RAJADA] > 0) ? 1 : 0;
    j.proximaRajada = p.relogio + 0.1;
    j.proximoTiro = p.relogio + intervaloTiro(p);
    if(DIR_X[mira] != 0) j.olhandoEsquerda = DIR_X[mira] < 0;
}

bool upgradesNoMaximo(const Jogador& j) {
    for(int u = 0; u < TOTAL_UPGRADES; u++)
        if(j.upgrade[u] < MAXIMO_UPGRADE[u]) return false;
    return true;
}

void ganharXp(Partida& p, int valor) {
    Jogador& j = p.jogador;
    j.xp += valor;
    while(j.xp >= j.xpProximo) {
        j.xp -= j.xpProximo;
        j.nivel++;
        j.xpProximo = 10 + 8 * (j.nivel - 1);
        j.vida = vidaMaxima(j);
        // Nivel par: upgrade das facas. Nivel impar (ou upgrades no maximo): atributos.
        if(j.nivel % 2 == 0 && !upgradesNoMaximo(j)) {
            j.upgradesPendentes++;
            avisar(p, "Subiu para o nivel " + to_string(j.nivel) + "! Escolha um upgrade da arma.");
        }
        else {
            j.pontosAtributo += 1;
            avisar(p, "Subiu para o nivel " + to_string(j.nivel) + "! Escolha 1 atributo.");
        }
        tocarSom(SOM_NIVEL);
    }
}

void atualizarGemas(Partida& p, float dt) {
    Jogador& j = p.jogador;
    for(Gema& gema : p.gemas) {
        if(!gema.ativa) continue;
        float d = distancia(gema.x, gema.y, centroX(j), centroY(j));
        if(d < 110 && d > 0) {                         // ima: a gema voa ate o jogador
            float passo = min(d, 380 * dt);
            gema.x += (centroX(j) - gema.x) / d * passo;
            gema.y += (centroY(j) - gema.y) / d * passo;
        }
        if(pontoNaCaixa(gema.x, gema.y, aumentar(caixa(j), 4))) {
            gema.ativa = false;
            ganharXp(p, gema.valor);
        }
    }
}

void aplicarAtributo(Jogador& j, int atributo) {
    if(atributo < 0 || atributo >= TOTAL_ATRIBUTOS || j.pontosAtributo <= 0) return;
    j.atributo[atributo]++;
    j.pontosAtributo--;
    if(atributo == VITALIDADE) j.vida += 15;
}

void aplicarUpgrade(Jogador& j, int upgrade) {
    if(upgrade < 0 || upgrade >= TOTAL_UPGRADES || j.upgradesPendentes <= 0) return;
    if(j.upgrade[upgrade] >= MAXIMO_UPGRADE[upgrade]) return;
    j.upgrade[upgrade]++;
    j.upgradesPendentes--;
}

// ================================ INIMIGOS ================================

bool terrenoLivreInimigo(const Partida& p, const Inimigo& inimigo, const Rectangle& r) {
    if(!caixaLivre(p, r)) return false;                                     // respeita paredes
    if(inimigo.tipo == LICH) {                                              // o boss nao sai da arena
        Rectangle arena = caixaDaSala(p.salas[p.salaSaida]);
        if(r.x < arena.x || r.y < arena.y || r.x + r.width > arena.x + arena.width ||
           r.y + r.height > arena.y + arena.height) return false;
    }
    // A sala inicial fica acessivel aos mobs depois do dialogo com o mago.
    return true;
}

bool podeOcuparInimigo(const Partida& p, const Inimigo& inimigo, const Rectangle& r) {
    if(!terrenoLivreInimigo(p, inimigo, r)) return false;
    if(sobrepoe(r, caixa(p.jogador))) return false;
    // Monstros podem cruzar uns aos outros em corredores estreitos.
    return true;
}

// Tenta andar. O ogro quebra paredes rachadas em que esbarra.
bool moverInimigo(Partida& p, Inimigo& e, float dx, float dy) {
    Rectangle destino = caixa(e);
    destino.x += dx;
    destino.y += dy;
    if(podeOcuparInimigo(p, e, destino)) {
        e.x = destino.x;
        e.y = destino.y;
        return true;
    }
    if(e.tipo == OGRO && caixaTocaCelula(p, destino, PAREDE_RACHADA)) {
        for(int by = bloco(destino.y); by <= bloco(destino.y + destino.height - 0.01f); by++)
            for(int bx = bloco(destino.x); bx <= bloco(destino.x + destino.width - 0.01f); bx++)
                if(celula(p, bx, by) == PAREDE_RACHADA) p.mapa[by][bx] = CHAO;
        if(inimigoVisivel(p, e)) avisar(p, "Um ogro derrubou uma parede!");
    }
    return false;
}

// Item mais proximo que um goblin poderia roubar (nao rouba a chave).
Item* itemParaRoubar(Partida& p, const Inimigo& e) {
    Item* melhor = nullptr;
    float menor = 300;
    for(Item& item : p.itens) {
        if(!item.ativo || item.tipo == ITEM_CHAVE) continue;
        float d = distancia(item.x, item.y, centroX(e), centroY(e));
        if(d < menor) {
            menor = d;
            melhor = &item;
        }
    }
    return melhor;
}

void inimigoInteragirComItens(Partida& p, Inimigo& e) {
    if(e.tipo != GOBLIN && e.tipo != OGRO) return;
    Item* item = itemNaCaixa(p, caixa(e));
    if(item == nullptr || item->tipo == ITEM_CHAVE) return;
    bool visto = inimigoVisivel(p, e);
    if(e.tipo == GOBLIN && e.carregando.size() < 3) {
        e.carregando.push_back(item->tipo);
        item->ativo = false;
        if(visto) avisar(p, string("Um goblin roubou: ") + ITENS[item->tipo].nome + "!");
    }
    else if(e.tipo == OGRO) {
        item->ativo = false;
        if(visto) avisar(p, string("O ogro esmagou: ") + ITENS[item->tipo].nome + "!");
    }
}

// Normaliza (dx, dy) para que andar na diagonal nao seja mais rapido.
void normalizar(float& dx, float& dy) {
    float tamanho = sqrtf(dx * dx + dy * dy);
    if(tamanho > 0) {
        dx /= tamanho;
        dy /= tamanho;
    }
}

// Busca em largura considerando a hitbox inteira, nao apenas o centro.
// A rota usa centros de blocos e movimentos ortogonais.
float centroBloco(int b);

// Verifica a hitbox ao longo de todo o segmento, inclusive nas curvas.
bool caminhoLivreInimigo(const Partida& p, const Inimigo& e, float ax, float ay, float bx, float by) {
    Rectangle r = caixa(e);
    int passos = max(1, (int)ceilf(distancia(ax, ay, bx, by) / 4.0f));
    for(int i=0; i<=passos; i++) {
        float t = (float)i/passos;
        r.x = ax+(bx-ax)*t-r.width/2;
        r.y = ay+(by-ay)*t-r.height/2;
        if(!terrenoLivreInimigo(p,e,r)) return false;
    }
    return true;
}

void calcularRotaInimigo(const Partida& p, Inimigo& e, float tx, float ty) {
    const int N = MAPA_LARGURA * MAPA_ALTURA;
    int anterior[N], fila[N];
    fill(anterior, anterior+N, -1);
    e.rota.clear(); e.passoRota=0;
    int sx=bloco(centroX(e)), sy=bloco(centroY(e));
    int a=0,b=0,melhor=-1;
    float menor=1e30f;
    // Comeca em um centro realmente acessivel a partir da posicao atual.
    for(int y=sy-1;y<=sy+1;y++) for(int x=sx-1;x<=sx+1;x++) {
        if(!dentroDoMapa(x,y)) continue;
        if(!caminhoLivreInimigo(p,e,centroX(e),centroY(e),centroBloco(x),centroBloco(y))) continue;
        int n=y*MAPA_LARGURA+x; anterior[n]=n; fila[b++]=n;
    }
    const int mx[]={1,-1,0,0}, my[]={0,0,1,-1};
    while(a<b) {
        int atual=fila[a++], x=atual%MAPA_LARGURA,y=atual/MAPA_LARGURA;
        float cx=centroBloco(x),cy=centroBloco(y);
        float d=distancia(cx,cy,tx,ty);
        if(d<menor) { menor=d; melhor=atual; }
        if(x==bloco(tx)&&y==bloco(ty)) break;
        for(int k=0;k<4;k++) {
            int nx=x+mx[k],ny=y+my[k];
            if(!dentroDoMapa(nx,ny)) continue;
            int n=ny*MAPA_LARGURA+nx;
            if(anterior[n]!=-1 || !caminhoLivreInimigo(p,e,cx,cy,centroBloco(nx),centroBloco(ny))) continue;
            anterior[n]=atual; fila[b++]=n;
        }
    }
    if(melhor<0) return;
    for(int n=melhor;;n=anterior[n]) {
        e.rota.push_back(n);
        if(anterior[n]==n) break;
    }
    reverse(e.rota.begin(),e.rota.end());
}

void seguirRotaInimigo(const Partida& p, Inimigo& e, float tx, float ty, float& dx, float& dy) {
    float cx=centroX(e),cy=centroY(e);
    if(caminhoLivreInimigo(p,e,cx,cy,tx,ty)) {
        e.rota.clear(); e.passoRota=0;
        dx=tx-cx; dy=ty-cy; e.distanciaPassoRota=sqrtf(dx*dx+dy*dy); normalizar(dx,dy); return;
    }
    int alvo=bloco(ty)*MAPA_LARGURA+bloco(tx);
    if(p.relogio>=e.recalcularRota && (e.alvoRota!=alvo || e.passoRota>=e.rota.size())) {
        calcularRotaInimigo(p,e,tx,ty);
        e.alvoRota=alvo; e.recalcularRota=p.relogio+0.45;
    }
    while(e.passoRota<e.rota.size()) {
        int n=e.rota[e.passoRota];
        dx=centroBloco(n%MAPA_LARGURA)-cx; dy=centroBloco(n/MAPA_LARGURA)-cy;
        float d=sqrtf(dx*dx+dy*dy);
        if(d>0.1f) { e.distanciaPassoRota=d; normalizar(dx,dy); return; }
        e.passoRota++;
    }
    dx=dy=0;
}

// Decide para onde o inimigo quer ir agora (dx, dy por referencia).
void escolherDirecao(Partida& p, Inimigo& e, float& dx, float& dy) {
    const ModeloInimigo& m = MODELOS[e.tipo];
    const Jogador& j = p.jogador;
    float distX = centroX(j) - centroX(e), distY = centroY(j) - centroY(e);
    float d = sqrtf(distX * distX + distY * distY);
    bool vejoJogador = d <= m.raioDeteccao && linhaDeVisaoPixels(p, centroX(e), centroY(e), centroX(j), centroY(j));
    if(vejoJogador && e.perseguindo) e.perseguirAte = p.relogio + 5.0;

    // De tempos em tempos decide entre perseguir e andar a esmo (aleatorio).
    if(p.relogio >= e.proximaDecisao) {
        e.perseguindo = (e.perseguindo && p.relogio < e.perseguirAte) || (vejoJogador && sortear(chancePerseguir));
        if(vejoJogador && e.perseguindo) e.perseguirAte = p.relogio + 5.0;
        if(e.tipo == LICH) e.perseguindo = vejoJogador;
        if(!e.perseguindo) {
            e.direcaoX = static_cast<float>(aleatorio(-1, 1));
            e.direcaoY = static_cast<float>(aleatorio(-1, 1));
        }
        e.proximaDecisao = p.relogio + aleatorio(5, 12) / 10.0;
    }

    dx = e.direcaoX;
    dy = e.direcaoY;

    if(e.tipo == GOBLIN) {
        if(!e.carregando.empty() && vejoJogador && d < 250) {     // foge com o roubo
            dx = -distX;
            dy = -distY;
            normalizar(dx, dy);
            return;
        }
        Item* alvo = itemParaRoubar(p, e);
        if(!e.perseguindo && !vejoJogador && alvo != nullptr && e.carregando.size() < 3 && caminhoLivreInimigo(p, e, centroX(e), centroY(e), alvo->x, alvo->y)) {
            seguirRotaInimigo(p, e, alvo->x, alvo->y, dx, dy);
            return;
        }
    }
    if(!e.perseguindo) {
        if(e.tipo == LICH) { normalizar(dx, dy); return; }
        // Patrulha salas conectadas, usando a mesma busca de rota da perseguicao.
        if(p.relogio >= e.proximaPatrulha || distancia(centroX(e), centroY(e), e.patrulhaX, e.patrulhaY) < 12) {
            e.proximaPatrulha = p.relogio + aleatorio(6, 12);
            for(int tentativa = 0; tentativa < 12; tentativa++) {
                const Sala& sala = p.salas[aleatorio(0, TOTAL_SALAS - 1)];
                float x, y;
                if(!pontoLivreNaSala(p, sala, x, y)) continue;
                Rectangle r = caixa(e); r.x = x-r.width/2; r.y = y-r.height/2;
                if(!terrenoLivreInimigo(p, e, r)) continue;
                calcularRotaInimigo(p, e, x, y);
                if(e.rota.empty() || e.rota.back() != bloco(y)*MAPA_LARGURA+bloco(x)) continue;
                e.patrulhaX=x; e.patrulhaY=y;
                e.alvoRota=bloco(y)*MAPA_LARGURA+bloco(x);
                e.recalcularRota=p.relogio+0.45;
                break;
            }
        }
        if(e.patrulhaX > 0) seguirRotaInimigo(p, e, e.patrulhaX, e.patrulhaY, dx, dy);
        else normalizar(dx, dy);
        return;
    }
    seguirRotaInimigo(p, e, centroX(j), centroY(j), dx, dy);
    if(e.tipo == ESQUELETO && vejoJogador) {        // arqueiro mantem distancia
        if(d < 170) { dx = -distX; dy = -distY; normalizar(dx, dy); }
        else if(d < 280) { dx = 0; dy = 0; }
    }
    if(e.tipo == MORCEGO && vejoJogador && d < 65) { // voo desajeitado apenas perto do alvo
        dx += aleatorioReal(-0.9f, 0.9f);
        dy += aleatorioReal(-0.9f, 0.9f);
        normalizar(dx, dy);
    }
}

// Primeira direcao (0..7) em que um tiro saindo de (x, y) acertaria a caixa
// do alvo antes de bater numa parede, ou -1. Usada pela IA e pelo
// esqueleto: simula o caminho do tiro em passos de 4 pixels.
int direcaoDeTiro(const Partida& p, float x, float y, const Rectangle& alvo, float alcance) {
    for(int d = 0; d < 8; d++) {
        float tx = x, ty = y;
        for(float percorrido = 0; percorrido < alcance; percorrido += 4) {
            tx += DIR_X[d] * 4;
            ty += DIR_Y[d] * 4;
            if(solida(celulaNoPonto(p, tx, ty))) break;
            if(pontoNaCaixa(tx, ty, alvo)) return d;
        }
    }
    return -1;
}

void ataquesEspeciais(Partida& p, Inimigo& e) {
    const ModeloInimigo& m = MODELOS[e.tipo];
    const Jogador& j = p.jogador;
    bool visto = inimigoVisivel(p, e);

    if(e.tipo == ESQUELETO && visto && p.relogio >= e.proximoTiro) {
        int d = direcaoDeTiro(p, centroX(e), centroY(e), aumentar(caixa(j), 6), 450);
        if(d >= 0) {
            criarProjetil(p, centroX(e), centroY(e), d, DO_INIMIGO, m.dano, m.acerto, 1, 450, 300, TIRO_OSSO);
            e.proximoTiro = p.relogio + 1.8;
        }
    }
    if(e.tipo == LICH && visto && p.relogio >= e.proximoTiro) {
        for(int d = 0; d < 8; d++)
            criarProjetil(p, centroX(e), centroY(e), d, DO_INIMIGO, 14, m.acerto, 1, 700, 210, TIRO_ORBE);
        e.proximoTiro = p.relogio + intervaloMagiaBoss;
    }
    if(e.tipo == LICH && !e.invocou && e.vida <= e.vidaMaxima / 2) {
        e.invocou = true;
        avisar(p, "O Lich Rei invocou mortos-vivos!");
        int salaBoss = p.salaSaida;
        for(int k = 0; k < 3; k++) criarInimigo(p, ZUMBI, p.salas[salaBoss]);
    }
}

void atualizarInimigos(Partida& p, float dt) {
    Jogador& j = p.jogador;
    // Indices (e nao referencias): o boss pode criar inimigos e o vetor cresce.
    for(size_t k = 0; k < p.inimigos.size(); k++) {
        if(!p.inimigos[k].vivo) continue;
        Inimigo& e = p.inimigos[k];
        const ModeloInimigo& m = MODELOS[e.tipo];

        float dx = 0, dy = 0;
        e.distanciaPassoRota = 0;
        escolherDirecao(p, e, dx, dy);
        float velocidade = m.velocidade * (e.tipo == LICH && e.vida < e.vidaMaxima / 2 ? 1.5f : 1.0f);
        float passo = velocidade * dt;
        if(e.distanciaPassoRota > 0) passo = min(passo, e.distanciaPassoRota);
        float antesX=e.x, antesY=e.y;
        float passoX = dx * passo, passoY = dy * passo;
        if(passoX != 0 && !moverInimigo(p, e, passoX, 0) && !e.perseguindo) e.direcaoX = -e.direcaoX;
        if(passoY != 0 && !moverInimigo(p, e, 0, passoY) && !e.perseguindo) e.direcaoY = -e.direcaoY;
        if((dx != 0 || dy != 0) && distancia(antesX,antesY,e.x,e.y)<0.05f &&
           !sobrepoe(aumentar(caixa(e), 4), caixa(j))) {
            e.tempoTravado += dt;
            if(e.tempoTravado > 0.3) {
                e.rota.clear(); e.passoRota=0; e.recalcularRota=0; e.proximaDecisao=0;
                e.tempoTravado=0; e.proximaPatrulha=0;
            }
        } else e.tempoTravado=0;
        if(dx != 0) e.olhandoEsquerda = dx < 0;
        if(!m.voa && e.tipo != LICH && p.relogio >= e.proximoDanoArmadilha && caixaTocaArmadilhaAtiva(p, caixa(e))) {
            e.proximoDanoArmadilha = p.relogio + 1.0;
            atacarInimigo(p, e, 10);
            if(!e.vivo) continue;
        }
        inimigoInteragirComItens(p, e);

        // Encostou no jogador: ataque corpo a corpo.
        if(p.relogio >= e.proximoAtaque && sobrepoe(aumentar(caixa(e), 4), caixa(j))) {
            atacarJogador(p, e.miniBoss ? m.dano + 8 : m.dano, m.acerto, true);
            e.proximoAtaque = p.relogio + 1.0;
        }
        if(p.inimigos[k].vivo) ataquesEspeciais(p, p.inimigos[k]);
    }
}

int inimigosVivos(const Partida& p) {
    int total = 0;
    for(const Inimigo& e : p.inimigos)
        if(e.vivo && e.tipo != LICH) total++;
    return total;
}

// Novos inimigos surgem em salas longe da vista (permite farmar experiencia).
void reaparecerInimigos(Partida& p) {
    if(p.relogio < p.proximoRespawn) return;
    p.proximoRespawn = p.relogio + intervaloRespawn;
    if(inimigosVivos(p) >= MAX_INIMIGOS) return;
    int salaJogador = salaDoPonto(p, centroX(p.jogador), centroY(p.jogador));
    for(int tentativa = 0; tentativa < 10; tentativa++) {
        int i = aleatorio(0, TOTAL_SALAS - 1);
        const Sala& s = p.salas[i];
        if(s.tipo != SALA_COMUM || i == salaJogador) continue;
        if(caixaVisivel(p, caixaDaSala(s))) continue;
        criarInimigo(p, sortearInimigo(p.fase), s);
        return;
    }
}

// ============================ PROJETEIS ===================================

Inimigo* inimigoNoPonto(Partida& p, float x, float y, const Projetil& tiro) {
    for(Inimigo& e : p.inimigos) {
        if(!e.vivo) continue;
        if(find(tiro.atingidos.begin(), tiro.atingidos.end(), e.id) != tiro.atingidos.end()) continue;
        if(pontoNaCaixa(x, y, aumentar(caixa(e), 2))) return &e;
    }
    return nullptr;
}

// Um tiro bateu num bloco solido: rachaduras cedem com 3 tiros, barris explodem.
void tiroNaParede(Partida& p, int bx, int by) {
    if(celula(p, bx, by) == PAREDE_RACHADA) {
        p.rachaduras[by][bx]++;
        if(p.rachaduras[by][bx] >= 3) {
            // Derruba o grupo de rachaduras perto deste bloco.
            for(int y = by - 3; y <= by + 3; y++)
                for(int x = bx - 3; x <= bx + 3; x++)
                    if(celula(p, x, y) == PAREDE_RACHADA) p.mapa[y][x] = CHAO;
            avisar(p, "A parede rachada desmoronou! Uma passagem secreta!");
            tocarSom(SOM_PORTA);
        }
    }
    else if(celula(p, bx, by) == BARRIL) {
        p.mapa[by][bx] = CHAO;
        explodir(p, bx * BLOCO + BLOCO / 2.0f, by * BLOCO + BLOCO / 2.0f, 80);
    }
}

// REBOTE: o tiro pula para o inimigo mais proximo do que foi atingido.
void rebaterTiro(Partida& p, const Projetil& tiro, const Inimigo& atingido) {
    int nivel = p.jogador.upgrade[REBOTE];
    if(nivel <= 0 || !tiro.podeRebater) return;
    float x = centroX(atingido), y = centroY(atingido);
    const Inimigo* alvo = nullptr;
    float menor = 220;
    for(const Inimigo& e : p.inimigos) {
        if(!e.vivo || e.id == atingido.id) continue;
        float d = distancia(x, y, centroX(e), centroY(e));
        if(d < menor && linhaDeVisaoPixels(p, x, y, centroX(e), centroY(e))) {
            menor = d;
            alvo = &e;
        }
    }
    if(alvo == nullptr) return;
    float angulo = atan2f(centroY(*alvo) - y, centroX(*alvo) - x);
    int dano = max(1, tiro.dano * PCT_REBOTE[nivel] / 100);
    criarProjetilAngulo(p, x, y, angulo, DO_JOGADOR, dano, 100, 1, menor + 40, 520, tiro.visual);
    Projetil& novo = p.projeteis.back();
    novo.explodeAoAcertar = tiro.explodeAoAcertar;
    novo.atingidos.push_back(atingido.id);           // nao volta no mesmo inimigo
}

void atualizarProjeteis(Partida& p, float dt) {
    Jogador& j = p.jogador;
    for(size_t k = 0; k < p.projeteis.size(); k++) {
        if(!p.projeteis[k].ativo) continue;
        Projetil& tiro = p.projeteis[k];
        float velocidade = sqrtf(tiro.vx * tiro.vx + tiro.vy * tiro.vy);
        // Anda em pedacos de no maximo 4 pixels para nao "pular" um alvo.
        int pedacos = max(1, static_cast<int>(ceilf(velocidade * dt / 4)));
        float px = tiro.vx * dt / pedacos, py = tiro.vy * dt / pedacos;
        for(int passo = 0; passo < pedacos && p.projeteis[k].ativo; passo++) {
            Projetil& t = p.projeteis[k];
            t.x += px;
            t.y += py;
            t.alcanceRestante -= velocidade * dt / pedacos;
            if(t.alcanceRestante <= 0) {
                t.ativo = false;
            }
            else if(solida(celulaNoPonto(p, t.x, t.y))) {
                t.ativo = false;
                if(t.origem != DO_INIMIGO) tiroNaParede(p, bloco(t.x), bloco(t.y));
            }
            else if(t.origem == DO_INIMIGO) {
                if(pontoNaCaixa(t.x, t.y, aumentar(caixa(j), 2))) {
                    t.ativo = false;
                    atacarJogador(p, t.dano, t.acerto, true);
                }
            }
            else {
                Inimigo* alvo = inimigoNoPonto(p, t.x, t.y, t);
                if(alvo != nullptr) {
                    t.atingidos.push_back(alvo->id);
                    t.perfuracoesRestantes--;
                    if(t.perfuracoesRestantes <= 0) t.ativo = false;
                    // Copia: o rebote cria tiros novos e o vetor pode mudar de lugar.
                    Projetil tiro = t;
                    atacarInimigo(p, *alvo, tiro.dano, sortear(chanceCritico(j)));
                    if(tiro.explodeAoAcertar) explosaoDeFogo(p, centroX(*alvo), centroY(*alvo), tiro.dano, alvo->id);
                    rebaterTiro(p, tiro, *alvo);
                }
            }
        }
    }
}

// ============================== COMPANHEIRO ===============================
// O corvo voa atras do jogador. Quando ve uma gema ou um item por perto, vai
// buscar e traz ate o jogador (nao pega a chave, que o jogador deve achar).

const float ALCANCE_CORVO = 260;           // distancia maxima do jogador para buscar
const float VELOCIDADE_CORVO = 230;

bool corvoQuerItem(const Jogador& j, TipoItem tipo) {
    if(tipo == ITEM_CHAVE || ehArma(tipo)) return false;
    if(tipo == ITEM_POCAO) return j.pocoes < 5;
    if(tipo == ITEM_BOMBA) return j.bombas < 5;
    return true;
}

// Voa ate (alvoX, alvoY). Devolve a distancia que ainda falta.
float voarCorvo(Companheiro& c, float alvoX, float alvoY, float velocidade, float dt) {
    float d = distancia(c.x, c.y, alvoX, alvoY);
    if(d > 1) {
        float passo = min(d, velocidade * dt);
        c.x += (alvoX - c.x) / d * passo;
        c.y += (alvoY - c.y) / d * passo;
        if(fabsf(alvoX - c.x) > 1) c.olhandoEsquerda = alvoX < c.x;
    }
    return distancia(c.x, c.y, alvoX, alvoY);
}

// Entrega ao jogador o que o corvo trouxe.
void entregarAoJogador(Partida& p) {
    Companheiro& c = p.companheiro;
    if(c.carregaGema) ganharXp(p, c.valorGema);
    else if(!pegarItem(p, c.itemCarregado))                     // mochila cheia: deixa no chao
        soltarItem(p, centroX(p.jogador), centroY(p.jogador) + 18, c.itemCarregado);
    c.carregando = false;
}

void atualizarCompanheiro(Partida& p, float dt) {
    Companheiro& c = p.companheiro;
    Jogador& j = p.jogador;
    float jx = centroX(j), jy = centroY(j);

    if(distancia(c.x, c.y, jx, jy) > 600) {                      // ficou muito longe: teleporta
        c.x = jx;
        c.y = jy - 22;
    }

    // 1) Trazendo algo: volta ate o jogador e entrega.
    if(c.carregando) {
        if(voarCorvo(c, jx, jy - 10, VELOCIDADE_CORVO * 1.3f, dt) < 18) entregarAoJogador(p);
        return;
    }

    // 2) Procura a gema ou o item visivel mais proximo do jogador.
    Gema* gema = nullptr;
    Item* item = nullptr;
    float menor = ALCANCE_CORVO;
    for(Gema& g : p.gemas) {
        float d = distancia(g.x, g.y, jx, jy);
        if(g.ativa && d < menor && pontoVisivel(p, g.x, g.y)) {
            menor = d;
            gema = &g;
        }
    }
    for(Item& it : p.itens) {
        float d = distancia(it.x, it.y, jx, jy);
        if(it.ativo && d < menor && corvoQuerItem(j, it.tipo) && pontoVisivel(p, it.x, it.y)) {
            menor = d;
            item = &it;
            gema = nullptr;
        }
    }
    if(gema != nullptr) {
        if(voarCorvo(c, gema->x, gema->y, VELOCIDADE_CORVO, dt) < 10) {
            gema->ativa = false;
            c.carregando = true;
            c.carregaGema = true;
            c.valorGema = gema->valor;
        }
        return;
    }
    if(item != nullptr) {
        if(voarCorvo(c, item->x, item->y, VELOCIDADE_CORVO, dt) < 10) {
            item->ativo = false;
            c.carregando = true;
            c.carregaGema = false;
            c.itemCarregado = item->tipo;
        }
        return;
    }

    // 3) Nada para buscar: voa atras do jogador, balancando.
    float alvoX = jx + (j.olhandoEsquerda ? 34 : -34);
    float alvoY = jy - 22 + sinf(static_cast<float>(p.relogio) * 4) * 4;
    float d = distancia(c.x, c.y, alvoX, alvoY);
    voarCorvo(c, alvoX, alvoY, max(120.0f, d * 4), dt);
    if(d < 40) c.olhandoEsquerda = j.olhandoEsquerda;
}

// ================================== NPC ===================================

bool pertoDoNpc(const Partida& p) {
    return sobrepoe(caixa(p.jogador), aumentar(caixa(p.npc), 40));
}

void terminarDialogo(Partida& p) {
    p.dialogo = false;
    if(!p.npc.falou) {
        p.npc.falou = true;
        // O NPC muda o mapa: a barreira magica some.
        for(int y = 0; y < MAPA_ALTURA; y++)
            for(int x = 0; x < MAPA_LARGURA; x++)
                if(p.mapa[y][x] == BARREIRA) p.mapa[y][x] = CHAO;
        p.mapa[p.portaoMiniY][p.portaoMiniX] = BARREIRA;
        p.abrirSalaSeguraEm = p.relogio + 5.0;
        Rectangle destino = caixaDaSala(p.miniSala);
        Jogador& j = p.jogador;
        j.x = centroX(destino) - j.largura / 2;
        j.y = centroY(destino) - j.altura / 2;
        // Procura um bloco livre caso o centro tenha um barril.
        if(!caixaLivre(p, caixa(j))) {
            const Sala& sala = p.miniSala;
            bool achou = false;
            for(int y = sala.y; y < sala.y + sala.altura && !achou; y++)
                for(int x = sala.x; x < sala.x + sala.largura && !achou; x++) {
                    j.x = (x + 0.5f) * BLOCO - j.largura / 2;
                    j.y = (y + 0.5f) * BLOCO - j.altura / 2;
                    achou = caixaLivre(p, caixa(j));
                }
        }
        j.invulneravelAte = p.relogio + 5.0;
        p.companheiro.x = centroX(j) - 20;
        p.companheiro.y = centroY(j) - 20;
        atualizarVisao(p);
        avisar(p, "Sala segura! As passagens abrem em 5 segundos.");
        tocarSom(SOM_PORTA);
    }
}

// ======================= COMPUTADOR JOGA SOZINHO (IA) =====================
// A IA devolve os mesmos Comandos que o teclado. Para andar, faz uma busca em
// largura (BFS) pelos blocos do mapa e segue o centro do proximo bloco.

// O jogador (menor que um bloco) pode passar por este bloco? A porta conta
// como livre se ele tiver a chave (ao encostar, ela abre).
bool blocoAndavel(const Partida& p, int bx, int by, bool evitarArmadilhas) {
    Celula c = celula(p, bx, by);
    if(c == PORTA) return p.jogador.chave;
    if(solida(c)) return false;
    if(evitarArmadilhas && c == ARMADILHA) return false;
    return true;
}

// PONTEIRO PARA FUNCAO: cada objetivo da IA e uma funcao que diz se o bloco
// (bx, by) cumpre o objetivo.
typedef bool (*Objetivo)(const Partida&, int, int);

float centroBloco(int b) {
    return b * BLOCO + BLOCO / 2.0f;
}

bool objetivoNpc(const Partida& p, int bx, int by) {
    Rectangle n = caixa(p.npc);
    return distancia(centroBloco(bx), centroBloco(by), centroX(n), centroY(n)) < 60;
}

bool objetivoChave(const Partida& p, int bx, int by) {
    for(const Item& item : p.itens)
        if(item.ativo && item.tipo == ITEM_CHAVE && bloco(item.x) == bx && bloco(item.y) == by) return true;
    return false;
}

// Preferencia da IA entre as armas.
int valorArma(TipoItem arma) {
    if(arma == ITEM_ARCO) return 3;
    if(arma == ITEM_CAJADO) return 2;
    return 1;
}

bool vaiQuererItem(const Partida& p, TipoItem tipo) {
    const Jogador& j = p.jogador;
    if(ehArma(tipo)) return valorArma(tipo) > valorArma(j.arma);
    if(tipo == ITEM_POCAO) return j.pocoes < 5;
    if(tipo == ITEM_BOMBA) return j.bombas < 5;
    if(tipo == ITEM_ARMADURA) return !j.armaduraFerro;
    if(tipo == ITEM_BOTAS) return !j.botas;
    return tipo != ITEM_CHAVE;
}

bool objetivoItem(const Partida& p, int bx, int by) {
    for(const Item& item : p.itens)
        if(item.ativo && vaiQuererItem(p, item.tipo) && bloco(item.x) == bx && bloco(item.y) == by) return true;
    return false;
}

bool objetivoSaida(const Partida& p, int bx, int by) {
    return celula(p, bx, by) == SAIDA;
}

bool objetivoArena(const Partida& p, int bx, int by) {
    const Sala& a = p.salas[p.salaSaida];
    return bx >= a.x + 3 && bx < a.x + a.largura - 3 && by >= a.y + 2 && by < a.y + a.altura - 2;
}

// BFS: devolve (por referencia) o proximo bloco do caminho mais curto ate um
// bloco que cumpra o objetivo. 'limite' = distancia maxima procurada.
bool caminhoPara(const Partida& p, Objetivo objetivo, bool evitarArmadilhas, int limite,
                 int& proximoX, int& proximoY) {
    static int distanciaBloco[MAPA_ALTURA][MAPA_LARGURA];
    static int primeiro[MAPA_ALTURA][MAPA_LARGURA];
    static int fila[MAPA_ALTURA * MAPA_LARGURA];
    const int MX[4] = {1, -1, 0, 0};
    const int MY[4] = {0, 0, 1, -1};

    for(int y = 0; y < MAPA_ALTURA; y++)
        for(int x = 0; x < MAPA_LARGURA; x++) distanciaBloco[y][x] = -1;

    int inicioX = bloco(centroX(p.jogador)), inicioY = bloco(centroY(p.jogador));
    if(objetivo(p, inicioX, inicioY)) {
        proximoX = inicioX;
        proximoY = inicioY;
        return true;
    }
    int inicio = 0, fim = 0;
    fila[fim++] = inicioY * MAPA_LARGURA + inicioX;
    distanciaBloco[inicioY][inicioX] = 0;

    while(inicio < fim) {
        int x = fila[inicio] % MAPA_LARGURA, y = fila[inicio] / MAPA_LARGURA;
        inicio++;
        if(distanciaBloco[y][x] >= limite) continue;
        for(int d = 0; d < 4; d++) {
            int nx = x + MX[d], ny = y + MY[d];
            if(!dentroDoMapa(nx, ny) || distanciaBloco[ny][nx] != -1) continue;
            if(!blocoAndavel(p, nx, ny, evitarArmadilhas)) continue;
            distanciaBloco[ny][nx] = distanciaBloco[y][x] + 1;
            primeiro[ny][nx] = (distanciaBloco[y][x] == 0) ? ny * MAPA_LARGURA + nx : primeiro[y][x];
            if(objetivo(p, nx, ny)) {
                proximoX = primeiro[ny][nx] % MAPA_LARGURA;
                proximoY = primeiro[ny][nx] / MAPA_LARGURA;
                return true;
            }
            fila[fim++] = ny * MAPA_LARGURA + nx;
        }
    }
    return false;
}

// Tenta primeiro sem pisar em armadilhas; se nao houver caminho, aceita pisar.
// Anda em direcao ao centro do proximo bloco do caminho.
bool irPara(const Partida& p, Objetivo objetivo, int limite, Comandos& c) {
    int bx = 0, by = 0;
    if(!caminhoPara(p, objetivo, true, limite, bx, by) && !caminhoPara(p, objetivo, false, limite, bx, by))
        return false;
    float ex = centroBloco(bx) - centroX(p.jogador), ey = centroBloco(by) - centroY(p.jogador);
    c.dx = fabsf(ex) > 2 ? sinal(ex) : 0;
    c.dy = fabsf(ey) > 2 ? sinal(ey) : 0;
    return true;
}

bool existePorta(const Partida& p) {
    const Sala& s = p.salas[p.salaSaida];
    for(int y = s.y - 1; y <= s.y + s.altura; y++)
        for(int x = s.x - 1; x <= s.x + s.largura; x++)
            if(celula(p, x, y) == PORTA) return true;
    return false;
}

bool bossVivo(const Partida& p) {
    for(const Inimigo& e : p.inimigos)
        if(e.vivo && e.tipo == LICH) return true;
    return false;
}

// Quanto um tiro em alguma das 8 direcoes passaria longe do ponto (dx, dy).
float erroDeMira(float dx, float dy) {
    float menor = 1e9f;
    for(int d = 0; d < 8; d++) {
        if(dx * DIR_X[d] + dy * DIR_Y[d] <= 0) continue;
        menor = min(menor, fabsf(dx * DIR_Y[d] - dy * DIR_X[d]));
    }
    return menor;
}

// Escolhe o passo (entre as 9 opcoes) que melhor alinha o tiro com o alvo,
// mantendo distancia, desviando de magias e longe de armadilhas e paredes.
void movimentoDeCombate(Partida& p, const Inimigo& alvo, Comandos& c) {
    const Jogador& j = p.jogador;
    float distanciaIdeal = (alvo.tipo == LICH) ? 280.0f : (alvo.tipo == ESQUELETO ? 230.0f : 220.0f);
    float melhorNota = 1e9f;
    for(int oy = -1; oy <= 1; oy++)
        for(int ox = -1; ox <= 1; ox++) {
            float dx = static_cast<float>(ox), dy = static_cast<float>(oy);
            normalizar(dx, dy);
            Rectangle futuro = caixa(j);
            futuro.x += dx * 22;
            futuro.y += dy * 22;
            if((ox != 0 || oy != 0) && (!caixaLivre(p, futuro) || caixaTocaCelula(p, futuro, ARMADILHA)))
                continue;
            float cx = centroX(futuro), cy = centroY(futuro);
            float d = distancia(cx, cy, centroX(alvo), centroY(alvo));
            // Melhor nota (menor) onde o tiro acertaria de verdade.
            float nota = (direcaoDeTiro(p, cx, cy, caixa(alvo), 420) >= 0)
                         ? 0 : 6 + erroDeMira(centroX(alvo) - cx, centroY(alvo) - cy) / 10;
            if(d < distanciaIdeal) nota += (distanciaIdeal - d) / 12 * 3;
            if(d > distanciaIdeal + 160) nota += (d - distanciaIdeal - 160) / 12;
            for(const Inimigo& outro : p.inimigos) {
                if(!outro.vivo || &outro == &alvo) continue;
                float od = distancia(cx, cy, centroX(outro), centroY(outro));
                if(od < 130) nota += (130 - od) / 12 * 2;
            }
            // Desvia de magias e flechas que vao passar por perto.
            for(const Projetil& t : p.projeteis) {
                if(!t.ativo || t.origem != DO_INIMIGO) continue;
                for(float tempo = 0; tempo <= 0.5f; tempo += 0.05f)
                    if(distancia(t.x + t.vx * tempo, t.y + t.vy * tempo, cx, cy) < 22) {
                        nota += 8;
                        break;
                    }
            }
            int livres = 0;                              // evita ficar encurralado
            for(int vy = -1; vy <= 1; vy++)
                for(int vx = -1; vx <= 1; vx++) {
                    Rectangle volta = futuro;
                    volta.x += vx * 28;
                    volta.y += vy * 28;
                    if(caixaLivre(p, volta)) livres++;
                }
            nota += (9 - livres) * 1.5f;
            if(nota < melhorNota) {
                melhorNota = nota;
                c.dx = static_cast<float>(ox);
                c.dy = static_cast<float>(oy);
            }
        }
}

void distribuirAutomatico(Jogador& j) {
    const int ordem[6] = {VITALIDADE, RESISTENCIA, AGILIDADE, VITALIDADE, FORCA, RESISTENCIA};
    while(j.pontosAtributo > 0) {
        int gastos = 0;
        for(int a = 0; a < TOTAL_ATRIBUTOS; a++) gastos += j.atributo[a] - 1;
        aplicarAtributo(j, ordem[gastos % 6]);
    }
}

// A IA sobe sempre o upgrade que esta mais atrasado (empate: mao rapida, rebote, rajada).
void escolherUpgradeAutomatico(Jogador& j) {
    const int ordem[TOTAL_UPGRADES] = {MAO_RAPIDA, REBOTE, RAJADA};
    while(j.upgradesPendentes > 0 && !upgradesNoMaximo(j)) {
        int melhor = -1;
        for(int k = 0; k < TOTAL_UPGRADES; k++) {
            int u = ordem[k];
            if(j.upgrade[u] >= MAXIMO_UPGRADE[u]) continue;
            if(melhor < 0 || j.upgrade[u] < j.upgrade[melhor]) melhor = u;
        }
        aplicarUpgrade(j, melhor);
    }
    j.upgradesPendentes = 0;
}

bool objetivoSalaInicio(const Partida& p, int bx, int by) {
    const Sala& s = p.salas[p.salaInicio];
    return bx >= s.x + 2 && bx < s.x + s.largura - 2 && by >= s.y + 2 && by < s.y + s.altura - 2;
}

// 3 ou mais inimigos perto, ou vida baixa sem pocao.
bool precisaRecuar(const Partida& p) {
    const Jogador& j = p.jogador;
    int perto = 0;
    for(const Inimigo& e : p.inimigos)
        if(e.vivo && distancia(centroX(j), centroY(j), centroX(e), centroY(e)) < 200)
            perto += (e.tipo == OGRO) ? 2 : 1;                 // ogro conta como dois
    return perto >= 3 || (j.vida < vidaMaxima(j) * 0.45 && j.pocoes == 0);
}

Comandos decidirIA(Partida& p) {
    static int quadro = 0;
    quadro++;
    bool pulso = (quadro % 2 == 0);           // "aperta e solta" as teclas
    Comandos c;
    const Jogador& j = p.jogador;

    if(p.pausado) return c;
    if(p.dialogo) {
        c.interagir = pulso;
        return c;
    }
    if(!p.npc.falou) { c.interagir = pulso; return c; }
    if(j.vida < vidaMaxima(j) * 0.55 && j.pocoes > 0) c.pocao = pulso;
    int armaNoChao = armaSobJogador(p);                   // arma melhor embaixo: troca (E)
    if(armaNoChao >= 0 && valorArma(p.itens[armaNoChao].tipo) > valorArma(j.arma)) c.interagir = pulso;

    // 1) Combate: mira no inimigo visivel mais proximo (menos um que ela
    //    tenha desistido de acertar).
    Inimigo* alvo = nullptr;
    float menor = 520;
    for(Inimigo& e : p.inimigos) {
        if(!e.vivo || !inimigoVisivel(p, e)) continue;
        if(e.id == p.iaIgnorado && p.relogio < p.iaIgnorarAte) continue;
        float d = distancia(centroX(j), centroY(j), centroX(e), centroY(e));
        if(d < menor && linhaDeVisaoPixels(p, centroX(j), centroY(j), centroX(e), centroY(e))) {
            menor = d;
            alvo = &e;
        }
    }
    if(alvo != nullptr) {
        // Se em 6 s o alvo nao perdeu vida, ignora ele por 10 s (evita travar).
        if(alvo->id != p.iaAlvo || alvo->vida < p.iaVidaAlvo || p.relogio < p.iaDesde) {
            p.iaAlvo = alvo->id;
            p.iaVidaAlvo = alvo->vida;
            p.iaDesde = p.relogio;
        }
        if(p.relogio - p.iaDesde > 6 && alvo->tipo != LICH) {
            p.iaIgnorado = alvo->id;
            p.iaIgnorarAte = p.relogio + 10;
        }
        c.mira = direcaoDeTiro(p, centroX(j), centroY(j), caixa(*alvo), 420);
        if(menor < 330 || alvo->tipo == LICH) {
            movimentoDeCombate(p, *alvo, c);
            return c;
        }
    }

    // 2) Objetivos da fase, em ordem.
    if(!p.npc.falou) {
        if(pertoDoNpc(p)) c.interagir = pulso;
        else irPara(p, objetivoNpc, 100000, c);
        return c;
    }
    if(irPara(p, objetivoItem, 8, c) && (c.dx != 0 || c.dy != 0)) return c;          // item por perto

    if(existePorta(p) && !j.chave) {
        if(irPara(p, objetivoChave, 100000, c)) return c;
    }
    if(p.fase == TOTAL_FASES) {
        if(bossVivo(p) && irPara(p, objetivoArena, 100000, c)) return c;
    }
    else if(irPara(p, objetivoSaida, 100000, c)) {
        return c;
    }
    c.dx = static_cast<float>(aleatorio(-1, 1));          // nada a fazer: anda a esmo
    c.dy = static_cast<float>(aleatorio(-1, 1));
    return c;
}

// =========================== TECLADO (JOGADOR) ============================

Comandos lerTeclado() {
    Comandos c;
    c.dx = static_cast<float>(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
    c.dy = static_cast<float>(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));

    // Numpad: a posicao da tecla e a direcao do tiro.
    const int teclasMira[8] = {KEY_KP_6, KEY_KP_9, KEY_KP_8, KEY_KP_7, KEY_KP_4, KEY_KP_1, KEY_KP_2, KEY_KP_3};
    for(int d = 0; d < 8; d++)
        if(IsKeyDown(teclasMira[d])) {
            c.mira = d;
            break;
        }
    // Alternativa: setas (duas juntas fazem diagonal).
    if(c.mira < 0) {
        int sx = IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT);
        int sy = IsKeyDown(KEY_DOWN) - IsKeyDown(KEY_UP);
        for(int d = 0; d < 8 && (sx != 0 || sy != 0); d++)
            if(sinal(DIR_X[d]) == sx && sinal(DIR_Y[d]) == sy) c.mira = d;
    }
    c.pocao = IsKeyPressed(KEY_ONE);
    c.bomba = IsKeyPressed(KEY_TWO);
    c.interagir = IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
    c.pausar = IsKeyPressed(KEY_P);
    const int teclasAtributo[TOTAL_ATRIBUTOS][2] = {
        {KEY_ONE, KEY_KP_1}, {KEY_TWO, KEY_KP_2}, {KEY_THREE, KEY_KP_3}, {KEY_FOUR, KEY_KP_4}, {KEY_FIVE, KEY_KP_5}};
    for(int a = 0; a < TOTAL_ATRIBUTOS; a++)
        if(IsKeyPressed(teclasAtributo[a][0]) || IsKeyPressed(teclasAtributo[a][1])) c.escolha = a;
    return c;
}

// ================================ PONTUACAO ===============================

int calcularPontuacao(const Partida& p, bool venceu) {
    const Jogador& j = p.jogador;
    int pontos = j.pontosInimigos + 25 * j.itensColetados + 50 * j.moedas
               + 300 * p.fasesConcluidas + 50 * (j.nivel - 1)
               - j.movimentos / 10 - 200 * j.vidasUsadas;
    pontos -= static_cast<int>(p.relogio) / 5;
    if(venceu) pontos += 2000 + max(0, 1500 - static_cast<int>(p.relogio)) * 2;
    pontos = static_cast<int>(pontos * multPontos);
    return max(0, pontos);
}

// ================================ PARTIDA =================================

void limparEntidades(Partida& p) {
    p.inimigos.erase(remove_if(p.inimigos.begin(), p.inimigos.end(),
        [](const Inimigo& e) { return !e.vivo; }), p.inimigos.end());
    p.projeteis.erase(remove_if(p.projeteis.begin(), p.projeteis.end(),
        [](const Projetil& t) { return !t.ativo; }), p.projeteis.end());
    p.gemas.erase(remove_if(p.gemas.begin(), p.gemas.end(),
        [](const Gema& g) { return !g.ativa; }), p.gemas.end());
    p.itens.erase(remove_if(p.itens.begin(), p.itens.end(),
        [](const Item& i) { return !i.ativo; }), p.itens.end());
    double agora = p.relogio;
    p.explosoes.erase(remove_if(p.explosoes.begin(), p.explosoes.end(),
        [agora](const Explosao& e) { return agora - e.inicio > 0.4; }), p.explosoes.end());
    p.textos.erase(remove_if(p.textos.begin(), p.textos.end(),
        [agora](const TextoFlutuante& t) { return agora - t.inicio > 0.8; }), p.textos.end());
}

void voltarAoInicio(Partida& p) {
    Rectangle area = caixaDaSala(p.salas[p.arenaTrancada ? p.salaSaida : p.salaInicio]);
    Jogador& j = p.jogador;
    j.x = centroX(area) - j.largura / 2;
    j.y = centroY(area) - j.altura / 2 + BLOCO;
    j.vida = vidaMaxima(j);
    j.invulneravelAte = p.relogio + 2.0;
    p.companheiro.x = centroX(j) - 40;
    p.companheiro.y = centroY(j) - 20;
}

// Atualiza um quadro do mundo e diz como a fase esta.
Situacao atualizarMundo(Partida& p, const Comandos& c, float dt) {
    Jogador& j = p.jogador;
    p.relogio += dt;

    if(c.interagir && !p.npc.falou && pertoDoNpc(p)) {
        p.dialogo = true;
        return JOGANDO;
    }
    if(!p.npc.falou) return JOGANDO; // aguarda a conversa antes de iniciar a fase
    if(p.abrirSalaSeguraEm > 0 && p.relogio >= p.abrirSalaSeguraEm) {
        p.mapa[p.portaoMiniY][p.portaoMiniX] = CHAO;
        p.abrirSalaSeguraEm = 0;
        avisar(p, "Passagens abertas! Explore a masmorra.");
        tocarSom(SOM_PORTA);
    }
    if(c.interagir) trocarArma(p);
    if(c.pocao) usarPocao(p);
    if(c.bomba) soltarBomba(p);

    float dx = c.dx, dy = c.dy;
    normalizar(dx, dy);
    float passo = velocidadeJogador(j) * dt;
    moverJogador(p, dx * passo, dy * passo);
    // Fecha todas as entradas somente quando o heroi esta inteiro na arena.
    if(p.fase == TOTAL_FASES && !p.arenaTrancada && !p.bossDerrotado) {
        Rectangle a = caixaDaSala(p.salas[p.salaSaida]);
        Rectangle b = caixa(j);
        if(b.x >= a.x && b.y >= a.y && b.x + b.width <= a.x + a.width && b.y + b.height <= a.y + a.height) {
            fecharEntradas(p, p.salas[p.salaSaida], BARREIRA);
            p.arenaTrancada = true;
            avisar(p, "Arena selada! Derrote o Lich Rei.");
            tocarSom(SOM_PORTA);
        }
    }
    j.andando = (dx != 0 || dy != 0);
    if(dx != 0 && c.mira < 0) j.olhandoEsquerda = dx < 0;

    if(!p.automatico || !atirarCPU(p)) atirarJogador(p, c.mira);
    coletarItens(p);
    atualizarGemas(p, dt);
    if(caixaTocaArmadilhaAtiva(p, caixa(j))) atacarJogador(p, 10, 100, false);

    atualizarProjeteis(p, dt);
    atualizarInimigos(p, dt);
    atualizarCompanheiro(p, dt);
    atualizarBombas(p);
    reaparecerInimigos(p);
    limparEntidades(p);
    atualizarVisao(p);

    if(j.vida <= 0) {
        j.vidas--;
        j.vidasUsadas++;
        tocarSom(SOM_MORTE);
        if(j.vidas <= 0) return SEM_VIDAS;
        voltarAoInicio(p);
        avisar(p, "Voce caiu! Restam " + to_string(j.vidas) + " vida(s).");
    }
    if(p.fase == TOTAL_FASES && p.bossDerrotado) return VENCEU;
    if(p.fase < TOTAL_FASES && caixaTocaCelula(p, caixa(j), SAIDA)) return FASE_CONCLUIDA;
    return JOGANDO;
}

// Um quadro de jogo: trata pausa, conversa com o mago e distribuicao de pontos
// (que param o tempo) antes de atualizar o mundo.
Situacao atualizarJogo(Partida& p, const Comandos& c, float dt) {
    if(c.pausar) p.pausado = !p.pausado;
    if(p.pausado) return JOGANDO;
    if(p.dialogo) {
        if(c.interagir) terminarDialogo(p);
        return JOGANDO;
    }
    Jogador& j = p.jogador;
    if(j.upgradesPendentes > 0) {
        if(p.automatico) escolherUpgradeAutomatico(j);
        else {
            aplicarUpgrade(j, c.escolha);
            return JOGANDO;
        }
    }
    if(j.pontosAtributo > 0) {
        if(p.automatico) distribuirAutomatico(j);
        else {
            aplicarAtributo(j, c.escolha);
            return JOGANDO;
        }
    }
    return atualizarMundo(p, c, dt);
}

void iniciarFase(Partida& p, int fase) {
    p.fase = fase;
    gerarMasmorra(p);
    atualizarVisao(p);
    avisar(p, "Pressione E para falar com o mago e entrar na fase.");
}

// PONTEIRO: a partida e grande (mapas da fase), entao fica na memoria dinamica.
// A fase 1 e criada dentro de jogar(), como as outras.
Partida* novaPartida(bool automatico) {
    Partida* p = new Partida();
    p->automatico = automatico;
    p->jogador.vidas = vidasIniciais;
    p->jogador.vida = vidaMaxima(p->jogador);
    return p;
}

// ================================ GRAFICOS ================================

struct Graficos {
    Texture2D heroi[2][2];          // [botas][armadura de ferro]
    Texture2D zumbi, morcego[2], goblin, esqueleto, ogro, lich, mago, corvo[2];
    Texture2D barril, gema;
    Texture2D itens[TOTAL_TIPOS_ITEM];
    Texture2D chao[TOTAL_FASES], parede[TOTAL_FASES], rachada[TOTAL_FASES], porta;
    Texture2D luz;
};

Graficos graficos;

// Monta uma textura a partir do desenho em letras. 'de' e 'para' trocam
// letras (cores): de[k] vira para[k]. Usado nas versoes do heroi.
Texture2D criarTextura(const char* const* linhas, const char* de = "", const char* para = "") {
    int altura = 0;
    while(linhas[altura] != nullptr) altura++;
    int largura = static_cast<int>(strlen(linhas[0]));
    Image imagem = GenImageColor(largura, altura, BLANK);
    for(int y = 0; y < altura; y++)
        for(int x = 0; x < largura; x++) {
            char letra = x < static_cast<int>(strlen(linhas[y])) ? linhas[y][x] : '.';
            const char* troca = strchr(de, letra);
            if(letra != '\0' && troca != nullptr) letra = para[troca - de];
            Color cor = corDaLetra(letra);
            if(cor.a > 0) ImageDrawPixel(&imagem, x, y, cor);
        }
    Texture2D textura = LoadTextureFromImage(imagem);
    UnloadImage(imagem);
    return textura;
}

Color ajustarCor(Color c, int delta) {
    return Color{static_cast<unsigned char>(limitar(c.r + delta, 0, 255)),
                 static_cast<unsigned char>(limitar(c.g + delta, 0, 255)),
                 static_cast<unsigned char>(limitar(c.b + delta, 0, 255)), c.a};
}

// Chao de lajes com manchas aleatorias.
Texture2D texturaChao(Color base, unsigned int semente) {
    mt19937 r(semente);
    Image imagem = GenImageColor(BLOCO, BLOCO, base);
    for(int k = 0; k < 60; k++)
        ImageDrawPixel(&imagem, r() % BLOCO, r() % BLOCO, ajustarCor(base, static_cast<int>(r() % 24) - 12));
    Color junta = ajustarCor(base, -16);
    ImageDrawRectangle(&imagem, 0, 0, BLOCO, 1, junta);
    ImageDrawRectangle(&imagem, 0, 0, 1, BLOCO, junta);
    ImageDrawRectangle(&imagem, 0, BLOCO / 2, BLOCO / 2, 1, junta);
    ImageDrawRectangle(&imagem, BLOCO / 2, BLOCO / 2, 1, BLOCO / 2, junta);
    Texture2D textura = LoadTextureFromImage(imagem);
    UnloadImage(imagem);
    return textura;
}

// Parede de tijolos; a rachada ganha rachaduras escuras.
Texture2D texturaParede(Color tijolo, Color rejunte, unsigned int semente, bool rachada) {
    mt19937 r(semente);
    Image imagem = GenImageColor(BLOCO, BLOCO, rejunte);
    for(int linha = 0; linha < 4; linha++) {
        int deslocamento = (linha % 2) * 8;
        for(int bx = -16; bx < BLOCO; bx += 16) {
            int x0 = bx + deslocamento;
            Color cor = ajustarCor(tijolo, static_cast<int>(r() % 24) - 12);
            ImageDrawRectangle(&imagem, x0 + 1, linha * 8 + 1, 15, 7, cor);
            ImageDrawRectangle(&imagem, x0 + 1, linha * 8 + 1, 15, 1, ajustarCor(cor, 25));
        }
    }
    if(rachada) {
        Color escuro = Color{15, 10, 12, 255};
        ImageDrawLine(&imagem, 9, 1, 15, 11, escuro);
        ImageDrawLine(&imagem, 15, 11, 11, 20, escuro);
        ImageDrawLine(&imagem, 11, 20, 19, 31, escuro);
        ImageDrawLine(&imagem, 15, 11, 25, 15, escuro);
        ImageDrawLine(&imagem, 11, 20, 4, 24, escuro);
    }
    Texture2D textura = LoadTextureFromImage(imagem);
    UnloadImage(imagem);
    return textura;
}

Texture2D texturaPorta() {
    Image imagem = GenImageColor(BLOCO, BLOCO, Color{96, 58, 28, 255});
    for(int x = 0; x < BLOCO; x += 8) ImageDrawRectangle(&imagem, x, 0, 1, BLOCO, Color{60, 34, 16, 255});
    ImageDrawRectangle(&imagem, 0, 3, BLOCO, 3, Color{210, 165, 40, 255});
    ImageDrawRectangle(&imagem, 0, 26, BLOCO, 3, Color{210, 165, 40, 255});
    ImageDrawRectangle(&imagem, 12, 12, 8, 9, Color{230, 190, 50, 255});
    ImageDrawRectangle(&imagem, 15, 15, 2, 4, Color{40, 25, 10, 255});
    Texture2D textura = LoadTextureFromImage(imagem);
    UnloadImage(imagem);
    return textura;
}

void carregarGraficos() {
    Graficos& g = graficos;
    g.heroi[0][0] = criarTextura(SPRITE_HEROI);
    g.heroi[1][0] = criarTextura(SPRITE_HEROI, "u", "G");             // botas verdes
    g.heroi[0][1] = criarTextura(SPRITE_HEROI, "bB", "gd");           // roupa de ferro
    g.heroi[1][1] = criarTextura(SPRITE_HEROI, "ubB", "Ggd");
    g.zumbi = criarTextura(SPRITE_ZUMBI);
    g.morcego[0] = criarTextura(SPRITE_MORCEGO_A);
    g.morcego[1] = criarTextura(SPRITE_MORCEGO_B);
    g.goblin = criarTextura(SPRITE_GOBLIN);
    g.esqueleto = criarTextura(SPRITE_ESQUELETO);
    g.ogro = criarTextura(SPRITE_OGRO);
    g.lich = criarTextura(SPRITE_LICH);
    g.mago = criarTextura(SPRITE_MAGO);
    g.corvo[0] = criarTextura(SPRITE_CORVO_A);
    g.corvo[1] = criarTextura(SPRITE_CORVO_B);
    g.barril = criarTextura(SPRITE_BARRIL);
    g.gema = criarTextura(SPRITE_GEMA);
    for(int i = 0; i < TOTAL_TIPOS_ITEM; i++) g.itens[i] = criarTextura(ITENS[i].sprite);
    for(int f = 0; f < TOTAL_FASES; f++) {
        g.chao[f] = texturaChao(TEMAS[f].chao, 10 + f);
        g.parede[f] = texturaParede(TEMAS[f].parede, TEMAS[f].rejunte, 20 + f, false);
        g.rachada[f] = texturaParede(TEMAS[f].parede, TEMAS[f].rejunte, 20 + f, true);
    }
    g.porta = texturaPorta();
    Image luz = GenImageGradientRadial(512, 512, 0.35f, Color{0, 0, 0, 0}, Color{0, 0, 0, 235});
    g.luz = LoadTextureFromImage(luz);
    UnloadImage(luz);
}

// Desenha uma textura com o centro-de-baixo em (x, y), ampliada 'escala'
// vezes; 'espelhar' vira para a esquerda.
void desenharSprite(Texture2D t, float x, float y, float escala, bool espelhar, Color cor) {
    Rectangle origem = {0, 0, static_cast<float>(espelhar ? -t.width : t.width), static_cast<float>(t.height)};
    Rectangle destino = {x - t.width * escala / 2, y - t.height * escala, t.width * escala, t.height * escala};
    DrawTexturePro(t, origem, destino, Vector2{0, 0}, 0, cor);
}

void desenharSombra(float x, float y, float largura) {
    DrawEllipse(static_cast<int>(x), static_cast<int>(y), largura / 2, largura / 6, Color{0, 0, 0, 90});
}

void textoComSombra(const char* texto, int x, int y, int tamanho, Color cor) {
    DrawText(texto, x + 2, y + 2, tamanho, BLACK);
    DrawText(texto, x, y, tamanho, cor);
}

void textoCentralizado(const char* texto, int centro, int y, int tamanho, Color cor) {
    textoComSombra(texto, centro - MeasureText(texto, tamanho) / 2, y, tamanho, cor);
}

const float ZOOM = 1.5f;                // pixel art ampliada

Camera2D cameraDaPartida(const Partida& p) {
    Camera2D camera = {};
    camera.zoom = ZOOM;
    camera.offset = Vector2{TELA_LARGURA / 2.0f, TELA_ALTURA / 2.0f + 20};
    // A camera segue o jogador, mas nao mostra alem da borda do mapa.
    float metadeX = TELA_LARGURA / 2.0f / ZOOM, metadeY = TELA_ALTURA / 2.0f / ZOOM;
    camera.target.x = max(metadeX, min(centroX(p.jogador), MAPA_LARGURA * BLOCO - metadeX));
    camera.target.y = max(metadeY - 50, min(centroY(p.jogador), MAPA_ALTURA * BLOCO - metadeY + 40));
    return camera;
}

// ------------------------------- cenario ---------------------------------

void desenharPortal(float cx, float cy, double tempo) {
    DrawCircleV(Vector2{cx, cy}, 30, Color{90, 40, 160, 90});
    for(int k = 0; k < 4; k++) {
        float raio = 26 - k * 6 + sinf(static_cast<float>(tempo) * 3 + k) * 2;
        Color cor = (k % 2 == 0) ? Color{170, 110, 255, 220} : Color{90, 220, 255, 220};
        DrawCircleLinesV(Vector2{cx, cy}, raio, cor);
    }
    for(int k = 0; k < 6; k++) {
        float angulo = static_cast<float>(tempo) * 2 + k * PI / 3;
        DrawCircleV(Vector2{cx + cosf(angulo) * 20, cy + sinf(angulo) * 20}, 2, Color{230, 210, 255, 255});
    }
}

void desenharCenario(const Partida& p, const Camera2D& camera) {
    int fase = p.fase - 1;
    // So desenha os blocos que aparecem na tela.
    int bx0 = max(0, bloco(camera.target.x - camera.offset.x / camera.zoom) - 1);
    int by0 = max(0, bloco(camera.target.y - camera.offset.y / camera.zoom) - 1);
    int bx1 = min(MAPA_LARGURA - 1, bx0 + static_cast<int>(TELA_LARGURA / camera.zoom) / BLOCO + 3);
    int by1 = min(MAPA_ALTURA - 1, by0 + static_cast<int>(TELA_ALTURA / camera.zoom) / BLOCO + 3);
    double tempo = GetTime();

    for(int by = by0; by <= by1; by++)
        for(int bx = bx0; bx <= bx1; bx++) {
            if(!p.explorado[by][bx]) continue;
            bool visto = p.visivel[by][bx];
            Color tom = visto ? WHITE : Color{80, 80, 105, 255};      // lembrado: escuro
            float x = static_cast<float>(bx * BLOCO), y = static_cast<float>(by * BLOCO);
            Celula c = static_cast<Celula>(p.mapa[by][bx]);
            if(c == PAREDE) {
                DrawTexture(graficos.parede[fase], static_cast<int>(x), static_cast<int>(y), tom);
                continue;
            }
            if(c == PAREDE_RACHADA) {
                DrawTexture(graficos.rachada[fase], static_cast<int>(x), static_cast<int>(y), tom);
                continue;
            }
            DrawTexture(graficos.chao[fase], static_cast<int>(x), static_cast<int>(y), tom);
            if(celula(p, bx, by - 1) == PAREDE)                         // sombra da parede
                DrawRectangleGradientV(static_cast<int>(x), static_cast<int>(y), BLOCO, 10,
                                       Color{0, 0, 0, 110}, Color{0, 0, 0, 0});

            if(c == PORTA) {
                DrawTexture(graficos.porta, static_cast<int>(x), static_cast<int>(y), tom);
            }
            else if(c == BARREIRA) {
                unsigned char alfa = static_cast<unsigned char>(110 + 60 * sinf(static_cast<float>(tempo) * 4 + bx));
                DrawRectangle(static_cast<int>(x), static_cast<int>(y), BLOCO, BLOCO, Color{220, 80, 240, alfa});
                DrawCircleV(Vector2{x + 8 + 16 * fmodf(static_cast<float>(tempo) + bx * 0.3f, 1.0f), y + 10},
                            2, Color{255, 220, 255, 230});
            }
            else if(c == ARMADILHA) {
                bool ativa = visto && armadilhaAtiva(p, bx, by);
                for(int k = 0; k < 3; k++) {
                    float px = x + 6 + k * 10, py = y + 22;
                    if(ativa) DrawTriangle(Vector2{px, py - 14}, Vector2{px - 5, py}, Vector2{px + 5, py},
                                           Color{215, 215, 225, 255});
                    else DrawCircleV(Vector2{px, py - 4}, 3, Color{20, 15, 20, 255});
                }
            }
            else if(c == BARRIL) {
                desenharSprite(graficos.barril, x + BLOCO / 2.0f, y + BLOCO, 2.5f, false, tom);
            }
        }

    // Desenha os portais depois do chao para que os outros quadrados
    // da area 2x2 nao cubram partes do portal.
    for(int by = by0; by <= by1; by++)
        for(int bx = bx0; bx <= bx1; bx++) {
            if(!p.explorado[by][bx]) continue;
            if(celula(p, bx, by) == SAIDA &&
               celula(p, bx - 1, by) != SAIDA &&
               celula(p, bx, by - 1) != SAIDA) {
                float x = static_cast<float>(bx * BLOCO);
                float y = static_cast<float>(by * BLOCO);
                desenharPortal(x + BLOCO, y + BLOCO, tempo);
            }
        }
}

// ------------------------------ entidades ---------------------------------

void desenharBarraVida(float x, float y, float largura, int vida, int maximo) {
    if(vida >= maximo) return;
    DrawRectangle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(largura), 4, Color{40, 0, 0, 200});
    DrawRectangle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(largura * max(0, vida) / maximo), 4,
                  Color{230, 60, 60, 255});
}

void desenharInimigo(const Partida& p, const Inimigo& e) {
    const ModeloInimigo& m = MODELOS[e.tipo];
    float cx = centroX(e), baixo = e.y + m.altura;
    Color cor = p.relogio < e.piscarAte ? Color{255, 90, 90, 255} : WHITE;
    float balanco = sinf(static_cast<float>(GetTime()) * 8 + e.id) * 1.5f;
    desenharSombra(cx, baixo, m.largura);
    switch(e.tipo) {
        case ZUMBI:     desenharSprite(graficos.zumbi, cx, baixo + 2 + balanco, 2, e.olhandoEsquerda, cor); break;
        case MORCEGO:   desenharSprite(graficos.morcego[static_cast<int>(GetTime() * 8 + e.id) % 2],
                                       cx, baixo - 6, 2, false, cor); break;
        case GOBLIN:    desenharSprite(graficos.goblin, cx, baixo + 2 + balanco, 1.8f, e.olhandoEsquerda, cor); break;
        case ESQUELETO: desenharSprite(graficos.esqueleto, cx, baixo + 2, 2, e.olhandoEsquerda, cor); break;
        case OGRO:      desenharSprite(graficos.ogro, cx, baixo + 2, 3, e.olhandoEsquerda, cor); break;
        case LICH: {
            DrawCircleV(Vector2{cx, centroY(e)}, 52, Color{150, 60, 220, 50});
            desenharSprite(graficos.lich, cx, baixo + 4 + balanco * 2, 5, e.olhandoEsquerda, cor);
            break;
        }
        default: break;
    }
    // Goblin mostra o que esta carregando.
    for(size_t k = 0; k < e.carregando.size(); k++)
        desenharSprite(graficos.itens[e.carregando[k]], cx - 10 + 10.0f * k, e.y - 4, 1, false, WHITE);
    if(e.tipo != LICH) desenharBarraVida(e.x, e.y - 10, m.largura, e.vida, e.vidaMaxima);
    if(e.miniBoss) {
        const char* nome = p.fase == 1 ? "Zumbi Guardiao" : (p.fase == 2 ? "Ogro Guardiao" : "Esqueleto Real");
        textoComSombra(nome, static_cast<int>(cx) - MeasureText(nome, 18)/2, static_cast<int>(e.y)-32, 18, GOLD);
    }
}

void desenharProjetil(const Projetil& t) {
    Vector2 pos = {t.x, t.y};
    float velocidade = sqrtf(t.vx * t.vx + t.vy * t.vy);
    Vector2 tras = {t.x - t.vx / velocidade * 12, t.y - t.vy / velocidade * 12};
    switch(t.visual) {
        case TIRO_FACA: {
            // Lamina prateada na frente, cabo marrom atras.
            float ux = t.vx / velocidade, uy = t.vy / velocidade;
            Vector2 meio = {t.x - ux * 9, t.y - uy * 9};
            Vector2 cabo = {t.x - ux * 14, t.y - uy * 14};
            DrawLineEx(meio, pos, 3, Color{215, 220, 230, 255});
            DrawLineEx(meio, pos, 1, Color{255, 255, 255, 255});
            DrawLineEx(cabo, meio, 3.5f, Color{120, 70, 35, 255});
            break;
        }
        case TIRO_FLECHA:
            DrawLineEx(tras, pos, 3, Color{150, 95, 45, 255});
            DrawCircleV(pos, 2.5f, Color{230, 230, 240, 255});
            break;
        case TIRO_FOGO:
            DrawCircleV(tras, 5, Color{255, 120, 30, 120});
            DrawCircleV(pos, 7, Color{255, 100, 20, 230});
            DrawCircleV(pos, 3.5f, Color{255, 240, 120, 255});
            break;
        case TIRO_OSSO:
            DrawLineEx(tras, pos, 3, Color{230, 225, 205, 255});
            break;
        case TIRO_ORBE:
            DrawCircleV(pos, 10, Color{170, 70, 255, 90});
            DrawCircleV(pos, 6, Color{190, 100, 255, 255});
            DrawCircleV(pos, 2.5f, Color{245, 220, 255, 255});
            break;
    }
}

void desenharJogador(const Partida& p) {
    const Jogador& j = p.jogador;
    float cx = centroX(j), baixo = j.y + j.altura;
    bool piscando = p.relogio < j.invulneravelAte && fmod(GetTime(), 0.16) < 0.08;
    desenharSombra(cx, baixo, 26);
    if(emFuria(p))                                       // aura vermelha da furia
        DrawCircleV(Vector2{cx, centroY(j)}, 24 + sinf(static_cast<float>(GetTime()) * 10) * 3,
                    Color{255, 50, 30, 70});
    if(piscando) return;
    float balanco = j.andando ? fabsf(sinf(static_cast<float>(GetTime()) * 14)) * -3 : 0;
    Color tom = emFuria(p) ? Color{255, 170, 160, 255} : WHITE;
    // Os itens mudam o visual: botas verdes, armadura de ferro e arma na mao.
    desenharSprite(graficos.heroi[j.botas][j.armaduraFerro], cx, baixo + 3 + balanco, 2, j.olhandoEsquerda, tom);
    float lado = j.olhandoEsquerda ? -1.0f : 1.0f;
    float maoY = baixo - 6 + balanco;
    if(j.arma == ITEM_ARCO)
        desenharSprite(graficos.itens[ITEM_ARCO], cx + lado * 14, maoY, 1.6f, j.olhandoEsquerda, WHITE);
    else if(j.arma == ITEM_CAJADO)
        desenharSprite(graficos.itens[ITEM_CAJADO], cx + lado * 14, maoY + 2, 1.7f, false, WHITE);
    else
        desenharSprite(graficos.itens[ITEM_FACA], cx + lado * 13, maoY - 2, 1.8f, j.olhandoEsquerda, WHITE);
}

void desenharEntidades(const Partida& p) {
    double tempo = GetTime();
    for(const Gema& g : p.gemas)
        if(g.ativa && pontoVisivel(p, g.x, g.y))
            desenharSprite(graficos.gema, g.x, g.y + 6 + sinf(static_cast<float>(tempo) * 6 + g.x) * 2, 2, false, WHITE);

    for(const Item& item : p.itens) {
        if(!item.ativo || !pontoVisivel(p, item.x, item.y)) continue;
        desenharSombra(item.x, item.y + 12, 18);
        float flutuar = sinf(static_cast<float>(tempo) * 3 + item.x) * 3;
        if(item.tipo == ITEM_CHAVE) DrawCircleV(Vector2{item.x, item.y}, 18, Color{255, 220, 60, 50});
        desenharSprite(graficos.itens[item.tipo], item.x, item.y + 12 + flutuar, 2, false, WHITE);
    }

    int armaNoChao = armaSobJogador(p);
    if(armaNoChao >= 0) {
        const Item& item = p.itens[armaNoChao];
        int bx = static_cast<int>(item.x) - 12, by = static_cast<int>(item.y) - 46;
        DrawRectangleRounded(Rectangle{static_cast<float>(bx), static_cast<float>(by), 24, 22}, 0.4f, 6, WHITE);
        DrawText("E", bx + 7, by + 2, 20, Color{60, 20, 90, 255});
        int largura = MeasureText(ITENS[item.tipo].nome, 14);
        textoComSombra(ITENS[item.tipo].nome, static_cast<int>(item.x) - largura / 2, by - 18, 14, WHITE);
    }

    for(const Bomba& b : p.bombas)
        desenharSprite(graficos.itens[ITEM_BOMBA], b.x, b.y + 12, 2, false,
                       fmod(tempo, 0.2) < 0.1 ? Color{255, 120, 120, 255} : WHITE);

    const Npc& n = p.npc;
    if(!n.falou && caixaVisivel(p, caixa(n))) {
        desenharSombra(centroX(caixa(n)), n.y + n.altura, 26);
        desenharSprite(graficos.mago, centroX(caixa(n)), n.y + n.altura + 2, 2, false, WHITE);
        if(pertoDoNpc(p) && !p.dialogo) {
            int bx = static_cast<int>(centroX(caixa(n))) - 12, by = static_cast<int>(n.y) - 30;
            DrawRectangleRounded(Rectangle{static_cast<float>(bx), static_cast<float>(by), 24, 22}, 0.4f, 6, WHITE);
            DrawText("E", bx + 7, by + 2, 20, Color{60, 20, 90, 255});
        }
        else if(!n.falou) {
            textoComSombra("!", static_cast<int>(centroX(caixa(n))) - 3,
                           static_cast<int>(n.y) - 26 + static_cast<int>(sinf(static_cast<float>(tempo) * 5) * 3),
                           24, Color{255, 220, 60, 255});
        }
    }

    for(const Inimigo& e : p.inimigos)
        if(e.vivo && inimigoVisivel(p, e)) desenharInimigo(p, e);

    for(const Projetil& t : p.projeteis)
        if(t.ativo && pontoVisivel(p, t.x, t.y)) desenharProjetil(t);

    const Companheiro& c = p.companheiro;
    desenharSombra(c.x, c.y + 26, 14);
    if(c.carregando) {                                   // o que ele traz, pendurado no bico
        float lado = c.olhandoEsquerda ? -1.0f : 1.0f;
        Texture2D carga = c.carregaGema ? graficos.gema : graficos.itens[c.itemCarregado];
        desenharSprite(carga, c.x + lado * 10, c.y + 16, 1.2f, false, WHITE);
    }
    desenharSprite(graficos.corvo[static_cast<int>(GetTime() * 7) % 2], c.x, c.y + 10, 2, c.olhandoEsquerda, WHITE);

    desenharJogador(p);

    for(const Explosao& e : p.explosoes) {
        float t = static_cast<float>((p.relogio - e.inicio) / 0.4);
        unsigned char alfa = static_cast<unsigned char>(220 * (1 - t));
        DrawCircleV(Vector2{e.x, e.y}, e.raio * (0.4f + 0.6f * t), Color{255, 120, 30, alfa});
        DrawCircleV(Vector2{e.x, e.y}, e.raio * 0.5f * (0.4f + 0.6f * t), Color{255, 230, 120, alfa});
    }

    for(const TextoFlutuante& t : p.textos) {
        float subir = static_cast<float>(p.relogio - t.inicio) * 40;
        int largura = MeasureText(t.texto.c_str(), 18);
        textoComSombra(t.texto.c_str(), static_cast<int>(t.x) - largura / 2, static_cast<int>(t.y - 18 - subir), 18, t.cor);
    }
}

// Escurece tudo longe do jogador (ambiente de masmorra).
void desenharLuz(const Partida& p, const Camera2D& camera) {
    Vector2 centro = GetWorldToScreen2D(Vector2{centroX(p.jogador), centroY(p.jogador)}, camera);
    float tamanho = 1300;
    Rectangle destino = {centro.x - tamanho / 2, centro.y - tamanho / 2, tamanho, tamanho};
    DrawTexturePro(graficos.luz, Rectangle{0, 0, 512, 512}, destino, Vector2{0, 0}, 0, WHITE);
    Color escuro = Color{0, 0, 0, 235};
    DrawRectangle(0, 0, TELA_LARGURA, static_cast<int>(destino.y), escuro);
    DrawRectangle(0, static_cast<int>(destino.y + tamanho), TELA_LARGURA, TELA_ALTURA, escuro);
    DrawRectangle(0, 0, static_cast<int>(destino.x), TELA_ALTURA, escuro);
    DrawRectangle(static_cast<int>(destino.x + tamanho), 0, TELA_LARGURA, TELA_ALTURA, escuro);
}

// ---------------------------------- HUD -----------------------------------

void desenharBarra(int x, int y, int largura, int altura, int valor, int maximo, Color fundo, Color cor, const char* texto) {
    DrawRectangle(x - 2, y - 2, largura + 4, altura + 4, Color{0, 0, 0, 200});
    DrawRectangle(x, y, largura, altura, fundo);
    DrawRectangle(x, y, largura * limitar(valor, 0, maximo) / max(1, maximo), altura, cor);
    DrawRectangle(x, y, largura * limitar(valor, 0, maximo) / max(1, maximo), altura / 3, ajustarCor(cor, 40));
    if(texto != nullptr) textoCentralizado(texto, x + largura / 2, y + (altura - 18) / 2, 18, WHITE);
}

void desenharEspaco(int x, int y, Texture2D icone, bool tem, const char* texto) {
    DrawRectangleRounded(Rectangle{static_cast<float>(x), static_cast<float>(y), 44, 44}, 0.2f, 6, Color{30, 26, 45, 230});
    DrawRectangleRoundedLinesEx(Rectangle{static_cast<float>(x), static_cast<float>(y), 44, 44}, 0.2f, 6, 2,
                                tem ? Color{150, 120, 220, 255} : Color{60, 55, 80, 255});
    DrawTexturePro(icone, Rectangle{0, 0, static_cast<float>(icone.width), static_cast<float>(icone.height)},
                   Rectangle{x + 7.0f, y + 7.0f, 30, 30}, Vector2{0, 0}, 0, tem ? WHITE : Color{255, 255, 255, 50});
    if(texto != nullptr && tem) textoComSombra(texto, x + 30, y + 28, 16, WHITE);
}

void desenharMinimapa(const Partida& p) {
    const int escala = 2;
    int largura = MAPA_LARGURA * escala, altura = MAPA_ALTURA * escala;
    int x0 = TELA_LARGURA - largura - 12, y0 = TELA_ALTURA - altura - 12;
    DrawRectangle(x0 - 4, y0 - 4, largura + 8, altura + 8, Color{10, 8, 16, 220});
    for(int by = 0; by < MAPA_ALTURA; by++)
        for(int bx = 0; bx < MAPA_LARGURA; bx++) {
            if(!p.explorado[by][bx]) continue;
            Color cor;
            switch(static_cast<Celula>(p.mapa[by][bx])) {
                case PAREDE: case PAREDE_RACHADA: cor = Color{95, 90, 110, 255}; break;
                case PORTA:     cor = Color{240, 190, 40, 255}; break;
                case BARREIRA:  cor = Color{220, 90, 240, 255}; break;
                case SAIDA:     cor = Color{170, 120, 255, 255}; break;
                case ARMADILHA: cor = Color{150, 50, 50, 255}; break;
                default:        cor = Color{45, 42, 58, 255};
            }
            DrawRectangle(x0 + bx * escala, y0 + by * escala, escala, escala, cor);
        }
    for(const Inimigo& e : p.inimigos)
        if(e.vivo && inimigoVisivel(p, e))
            DrawRectangle(x0 + bloco(centroX(e)) * escala, y0 + bloco(centroY(e)) * escala, 3, 3, Color{240, 60, 60, 255});
    for(const Item& item : p.itens)
        if(item.ativo && item.tipo == ITEM_CHAVE && p.explorado[bloco(item.y)][bloco(item.x)])
            DrawRectangle(x0 + bloco(item.x) * escala - 1, y0 + bloco(item.y) * escala - 1, 4, 4, Color{255, 230, 60, 255});
    if(fmod(GetTime(), 0.6) < 0.4)
        DrawRectangle(x0 + bloco(centroX(p.jogador)) * escala - 1, y0 + bloco(centroY(p.jogador)) * escala - 1, 4, 4,
                      Color{90, 230, 255, 255});
}

void desenharHud(const Partida& p) {
    const Jogador& j = p.jogador;
    DrawRectangle(0, 0, TELA_LARGURA, 92, Color{12, 10, 20, 250});
    DrawRectangle(0, 92, TELA_LARGURA, 2, Color{95, 70, 150, 255});

    textoComSombra("VIDA", 14, 10, 18, Color{255, 120, 120, 255});
    desenharBarra(70, 10, 224, 22, static_cast<int>(j.vida), vidaMaxima(j), Color{70, 10, 15, 255},
                  Color{215, 45, 55, 255}, TextFormat("%d / %d", max(0, static_cast<int>(j.vida)), vidaMaxima(j)));
    textoComSombra(TextFormat("NV %d", j.nivel), 14, 38, 18, Color{140, 240, 140, 255});
    desenharBarra(70, 42, 224, 14, j.xp, j.xpProximo, Color{15, 50, 20, 255}, Color{80, 210, 90, 255}, nullptr);

    for(int k = 0; k < j.vidas; k++)
        DrawTexturePro(graficos.itens[ITEM_CORACAO], Rectangle{0, 0, 12, 12},
                       Rectangle{308.0f + k * 24, 8, 22, 22}, Vector2{0, 0}, 0, WHITE);
    textoComSombra("vidas", 308, 36, 18, Color{200, 190, 220, 255});

    int x = 400;
    desenharEspaco(x, 10, graficos.itens[ITEM_POCAO], j.pocoes > 0, TextFormat("%d", j.pocoes));
    desenharEspaco(x + 50, 10, graficos.itens[ITEM_BOMBA], j.bombas > 0, TextFormat("%d", j.bombas));
    desenharEspaco(x + 100, 10, graficos.itens[ITEM_CHAVE], j.chave, nullptr);
    desenharEspaco(x + 150, 10, graficos.itens[j.arma], true, nullptr);
    desenharEspaco(x + 200, 10, graficos.itens[ITEM_ARMADURA], j.armaduraFerro, nullptr);
    desenharEspaco(x + 250, 10, graficos.itens[ITEM_BOTAS], j.botas, nullptr);
    desenharEspaco(x + 300, 10, graficos.itens[ITEM_FURIA], emFuria(p),
                   TextFormat("%d", static_cast<int>(j.furiaAte - p.relogio)));
    textoComSombra("1", x + 3, 8, 10, Color{200, 200, 200, 255});
    textoComSombra("2", x + 53, 8, 10, Color{200, 200, 200, 255});

    textoComSombra(TextFormat("Fase %d/%d - %s", p.fase, TOTAL_FASES, TEMAS[p.fase - 1].nome), 760, 10, 20,
                   Color{220, 200, 255, 255});
    textoComSombra(TextFormat("Dificuldade: %s", nomeDificuldade().c_str()), 760, 36, 18,
                   Color{225, 220, 240, 255});
    textoComSombra(TextFormat("PONTOS %d", calcularPontuacao(p, false)), 1080, 10, 20, Color{255, 220, 70, 255});
    textoComSombra(TextFormat("TEMPO %s", formatarTempo(static_cast<int>(p.relogio)).c_str()), 1080, 36, 20,
                   Color{200, 230, 255, 255});

    const char* rotulos[] = {"Pocao", "Bomba", "Chave", "Arma", "Ferro", "Botas", "Furia"};
    for(int i = 0; i < 7; i++) textoCentralizado(rotulos[i], x + i * 50 + 22, 58, 14, WHITE);
    textoComSombra(TextFormat("XP %d/%d", j.xp, j.xpProximo), 70, 64, 18, WHITE);
    textoComSombra(TextFormat("Itens: %d | Ouro: %d", j.itensColetados, j.moedas), 760, 64, 18, WHITE);
    // Atributos e numeros de combate (canto de baixo).
    DrawRectangle(0, TELA_ALTURA - 52, 760, 52, Color{12, 10, 20, 210});
    string atributos;
    for(int a = 0; a < TOTAL_ATRIBUTOS; a++)
        atributos += string(SIGLA_ATRIBUTO[a]) + " " + to_string(j.atributo[a]) + "    ";
    atributos += TextFormat("|  Rajada %d  Rebote %d  Mao rapida %d",
                            j.upgrade[RAJADA], j.upgrade[REBOTE], j.upgrade[MAO_RAPIDA]);
    textoComSombra(atributos.c_str(), 12, TELA_ALTURA - 46, 16, Color{230, 220, 255, 255});
    textoComSombra(TextFormat("Dano %d   Critico %d%%   Esquiva %d%%   Armadura %d   Abates %d",
                              danoJogador(p), chanceCritico(j), esquivaJogador(j), armaduraJogador(j), j.abates),
                   12, TELA_ALTURA - 24, 16, Color{225, 220, 240, 255});

    desenharMinimapa(p);

    // Barra do boss.
    for(const Inimigo& e : p.inimigos)
        if(e.vivo && e.tipo == LICH && inimigoVisivel(p, e)) {
            textoCentralizado("LICH REI", TELA_LARGURA / 2, 120, 22, Color{230, 150, 255, 255});
            desenharBarra(TELA_LARGURA / 2 - 260, 146, 520, 14, e.vida, e.vidaMaxima, Color{40, 10, 50, 255},
                          Color{170, 70, 230, 255}, nullptr);
        }

    if(p.relogio < p.mensagemAte)
        textoCentralizado(p.mensagem.c_str(), TELA_LARGURA / 2, TELA_ALTURA - 96, 22, Color{255, 225, 100, 255});
    if(p.automatico)
        textoComSombra("MODO AUTOMATICO: o computador esta jogando  (P pausa, ESC sai)", 12, 100, 18,
                       Color{120, 230, 255, 255});
}

// -------------------------------- janelas ---------------------------------

void caixaDeJanela(Rectangle r) {
    DrawRectangleRounded(r, 0.08f, 8, Color{22, 16, 38, 240});
    DrawRectangleRoundedLinesEx(r, 0.08f, 8, 3, Color{150, 110, 230, 255});
}

void desenharJanelas(const Partida& p) {
    const Jogador& j = p.jogador;
    if(p.pausado) {
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Color{0, 0, 0, 180});
        textoCentralizado("PAUSADO", TELA_LARGURA / 2, 300, 60, WHITE);
        textoCentralizado("P para continuar | ESC para sair", TELA_LARGURA / 2, 380, 24, WHITE);
    }
    else if(p.dialogo) {
        Rectangle r = {140, 440, 1000, 210};
        caixaDeJanela(r);
        desenharSprite(graficos.mago, 230, 620, 6, false, WHITE);
        textoComSombra("MAGO ELDRIN", 320, 460, 24, Color{210, 160, 255, 255});
        for(int k = 0; k < 4; k++)
            textoComSombra(TEMAS[p.fase - 1].historia[k], 320, 500 + k * 28, 20, WHITE);
        if(fmod(GetTime(), 1.0) < 0.7) textoComSombra("[E] teleportar", 980, 615, 18, Color{255, 220, 90, 255});
    }
    else if(!p.npc.falou) {
        caixaDeJanela(Rectangle{300, 565, 680, 90});
        textoCentralizado("FALE COM O MAGO", TELA_LARGURA/2, 578, 28, GOLD);
        textoCentralizado("Pressione E para iniciar a fase", TELA_LARGURA/2, 615, 22, WHITE);
    }
    else if(j.upgradesPendentes > 0 && !p.automatico) {
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Color{0, 0, 0, 120});
        Rectangle r = {290, 190, 700, 300};
        caixaDeJanela(r);
        textoCentralizado(TextFormat("NIVEL %d!", j.nivel), TELA_LARGURA / 2, 210, 40, Color{140, 240, 140, 255});
        textoCentralizado("Escolha um upgrade para a arma", TELA_LARGURA / 2, 260, 22, WHITE);
        for(int u = 0; u < TOTAL_UPGRADES; u++) {
            int y = 310 + u * 54;
            bool cheio = j.upgrade[u] >= MAXIMO_UPGRADE[u];
            DrawRectangleRounded(Rectangle{330, static_cast<float>(y), 620, 44}, 0.3f, 6,
                                 cheio ? Color{30, 26, 40, 255} : Color{40, 32, 64, 255});
            Color cor = cheio ? Color{120, 115, 135, 255} : WHITE;
            textoComSombra(TextFormat("%d", u + 1), 346, y + 11, 22, cheio ? cor : Color{255, 220, 90, 255});
            textoComSombra(TextFormat("%s (%d/%d)", NOME_UPGRADE[u], j.upgrade[u], MAXIMO_UPGRADE[u]), 384, y + 11, 22, cor);
            string efeito = cheio ? "no maximo" : textoUpgrade(u, j.upgrade[u] + 1);
            textoComSombra(efeito.c_str(), 600, y + 13, 18,
                           cheio ? cor : Color{180, 175, 200, 255});
        }
    }
    else if(j.pontosAtributo > 0 && !p.automatico) {
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Color{0, 0, 0, 120});
        Rectangle r = {290, 170, 700, 360};
        caixaDeJanela(r);
        textoCentralizado(TextFormat("NIVEL %d!", j.nivel), TELA_LARGURA / 2, 190, 40, Color{140, 240, 140, 255});
        textoCentralizado(TextFormat("Pontos para distribuir: %d", j.pontosAtributo), TELA_LARGURA / 2, 240, 22, WHITE);
        for(int a = 0; a < TOTAL_ATRIBUTOS; a++) {
            int y = 290 + a * 44;
            DrawRectangleRounded(Rectangle{330, static_cast<float>(y), 620, 36}, 0.3f, 6, Color{40, 32, 64, 255});
            textoComSombra(TextFormat("%d", a + 1), 346, y + 8, 22, Color{255, 220, 90, 255});
            textoComSombra(TextFormat("%s (%d)", NOME_ATRIBUTO[a], j.atributo[a]), 384, y + 8, 22, WHITE);
            textoComSombra(EFEITO_ATRIBUTO[a], 600, y + 10, 18, Color{180, 175, 200, 255});
        }
    }
    else if(p.pausado) {
        DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Color{0, 0, 0, 140});
        textoCentralizado("PAUSADO", TELA_LARGURA / 2, 300, 60, WHITE);
        textoCentralizado("P para continuar   |   ESC para sair", TELA_LARGURA / 2, 380, 22, Color{200, 190, 230, 255});
    }
}

void desenharPartida(const Partida& p) {
    Camera2D camera = cameraDaPartida(p);
    BeginMode2D(camera);
    desenharCenario(p, camera);
    desenharEntidades(p);
    EndMode2D();
    desenharLuz(p, camera);
    desenharHud(p);
    desenharJanelas(p);
}

// ================================= RANKING ================================

const char* CABECALHO_RANKING = "Data;Jogador;Dificuldade;Resultado;Pontuacao;Tempo;Nivel";

string dataAtual() {
    time_t agora = time(nullptr);
    tm* local = localtime(&agora);
    char texto[20];
    strftime(texto, sizeof(texto), "%d/%m/%Y %H:%M", local);
    return texto;
}

bool salvarRanking(RegistroRanking registro) {
    registro.data = dataAtual();

    ifstream consulta(ARQUIVO_RANKING, ios::binary | ios::ate);
    bool vazio = !consulta || consulta.tellg() == streampos(0);
    consulta.close();
    ofstream arquivo(ARQUIVO_RANKING, ios::app);
    if(!arquivo) return false;
    if(vazio) arquivo << CABECALHO_RANKING << '\n';
    arquivo << registro.data << ';' << registro.jogador << ';'
            << registro.dificuldade << ';' << registro.resultado << ';'
            << registro.pontuacao << ';' << registro.tempo << ';'
            << registro.nivel << '\n';
    arquivo.close();
    return !arquivo.fail();
}

vector<RegistroRanking> carregarRanking() {
    vector<RegistroRanking> registros;
    ifstream arquivo(ARQUIVO_RANKING);
    string linha;
    while(getline(arquivo, linha)) {
        if(linha.rfind("Data;", 0) == 0) continue;          // cabecalho
        istringstream campos(linha);
        RegistroRanking registro;
        string pontos, tempo, nivel;
        if(!getline(campos, registro.data, ';') ||
           !getline(campos, registro.jogador, ';') ||
           !getline(campos, registro.dificuldade, ';') ||
           !getline(campos, registro.resultado, ';') ||
           !getline(campos, pontos, ';') ||
           !getline(campos, tempo, ';') ||
           !getline(campos, nivel)) continue;
        istringstream numeros(pontos + " " + tempo + " " + nivel);
        if(!(numeros >> registro.pontuacao >> registro.tempo >> registro.nivel)) continue;
        registros.push_back(registro);
    }
    return registros;
}

// Ordena da maior para a menor pontuacao (bubble sort).
void ordenarRanking(vector<RegistroRanking>& registros) {
    int total = static_cast<int>(registros.size());
    for(int i = 0; i < total - 1; i++) {
        for(int j = 0; j < total - 1 - i; j++) {
            if(registros[j].pontuacao < registros[j + 1].pontuacao) {
                trocar(registros[j], registros[j + 1]);
            }
        }
    }
}

// =============================== LACO DE TELA =============================
// Como no jogo de console, cada tela tem o seu proprio laco: desenha, le as
// teclas e so retorna quando o jogador sai dela.
//
// O jogo desenha sempre numa "tela virtual" de 1280x720. No fim de cada
// quadro, essa imagem e ampliada para o tamanho real da janela (ou do
// monitor, em tela cheia), mantendo a proporcao e com faixas pretas se preciso.

RenderTexture2D telaVirtual;

void mostrarTelaVirtual() {
    float escala = min(GetScreenWidth() / static_cast<float>(TELA_LARGURA),
                       GetScreenHeight() / static_cast<float>(TELA_ALTURA));
    float largura = TELA_LARGURA * escala, altura = TELA_ALTURA * escala;
    Rectangle destino = {(GetScreenWidth() - largura) / 2, (GetScreenHeight() - altura) / 2, largura, altura};
    // A textura fica de cabeca para baixo na memoria; altura negativa desvira.
    Rectangle origem = {0, 0, static_cast<float>(TELA_LARGURA), -static_cast<float>(TELA_ALTURA)};
    ClearBackground(BLACK);
    DrawTexturePro(telaVirtual.texture, origem, destino, Vector2{0, 0}, 0, WHITE);
}

void comecarQuadro() {
    if(IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();     // tela cheia sem bordas
    if(temMusica) UpdateMusicStream(musica);
    BeginTextureMode(telaVirtual);
}

void terminarQuadro() {
    EndTextureMode();
    BeginDrawing();
    mostrarTelaVirtual();
    EndDrawing();
}

// Esquece as teclas ja apertadas (o ENTER que abriu a tela nao conta nela).
void limparTeclado() {
    PollInputEvents();
}

bool voltar() {
    return IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_BACKSPACE);
}

void fundoDeMenu() {
    ClearBackground(Color{14, 10, 22, 255});
    for(int y = 0; y < TELA_ALTURA; y += BLOCO)
        for(int x = 0; x < TELA_LARGURA; x += BLOCO)
            DrawTexture(graficos.parede[0], x, y, Color{50, 45, 70, 255});
    DrawRectangleGradientV(0, 0, TELA_LARGURA, TELA_ALTURA, Color{10, 6, 20, 120}, Color{10, 6, 20, 240});
    double t = GetTime();
    for(int k = 0; k < 40; k++) {                                    // brasas subindo
        float x = fmodf(k * 137.0f + sinf(static_cast<float>(t) + k) * 20, TELA_LARGURA);
        float y = TELA_ALTURA - fmodf(static_cast<float>(t) * (20 + k % 7 * 8) + k * 53, TELA_ALTURA);
        DrawCircleV(Vector2{x, y}, 1.5f + k % 3, Color{255, static_cast<unsigned char>(140 + k % 5 * 20), 60, 120});
    }
}

void titulo(const char* texto) {
    textoCentralizado(texto, TELA_LARGURA / 2, 40, 44, Color{255, 210, 90, 255});
    DrawRectangle(TELA_LARGURA / 2 - 300, 96, 600, 3, Color{150, 110, 230, 255});
}

void rodape(const char* texto) {
    textoCentralizado(texto, TELA_LARGURA / 2, TELA_ALTURA - 40, 18, Color{170, 160, 200, 255});
}

void baloesDoMago(const vector<string>& fala, int y) {
    int largura = 0;
    for(const string& l : fala) largura = max(largura, MeasureText(l.c_str(), 24));
    Rectangle r = {380, static_cast<float>(y), largura + 60.0f, fala.size() * 36 + 30.0f};
    DrawRectangleRounded(r, 0.15f, 8, Color{245, 240, 255, 240});
    DrawTriangle(Vector2{380, r.y + r.height - 40}, Vector2{340, r.y + r.height - 10}, Vector2{390, r.y + r.height - 15},
                 Color{245, 240, 255, 240});
    for(size_t k = 0; k < fala.size(); k++)
        DrawText(fala[k].c_str(), 410, y + 20 + static_cast<int>(k) * 36, 24, Color{50, 20, 80, 255});
    desenharSprite(graficos.mago, 230, 560 + sinf(static_cast<float>(GetTime()) * 2) * 5, 12, false, WHITE);
}

// ============================== TELAS DO MENU =============================

void telaComoJogar() {
    const char* linhas[] = {
        "HISTORIA: o Lich Rei despertou na Masmorra de Valdur. Desca as 3 fases (Cripta,",
        "Catacumbas e Covil) e derrote-o na arena da ultima fase.",
        "",
        "EM CADA FASE: fale com o mago (E) para abrir a barreira magica; explore - o mapa",
        "comeca escuro e aparece conforme voce anda; ache a CHAVE, abra a porta dourada",
        "e entre no portal. Na fase 3 a porta leva a arena do boss.",
        "",
        "CONTROLES: W A S D movem (tambem na diagonal)  |  Numpad 1-9 (ou setas) lancam facas",
        "na direcao da tecla  |  E fala / troca arma  |  1 pocao  |  2 bomba  |  P pausa  |  ESC sai",
        "",
        "BATALHA: seus tiros nunca erram; o dano e reduzido pela ARMADURA do inimigo e pode",
        "ser CRITICO (x2). Ja os ataques deles podem errar, conforme a sua ESQUIVA.",
        "NIVEIS: inimigos deixam gemas de experiencia. Nivel par: escolha 1 de 3 upgrades da arma",
        "(Rajada, Rebote, Mao rapida). Nivel impar: 1 ponto de atributo (Forca, Destreza, Agilidade,",
        "Vitalidade, Resistencia). Inimigos voltam longe da vista: da para farmar experiencia.",
        "",
        "ARMAS: faca, arco e cajado. Pise numa arma e aperte E para trocar; a sua fica no chao.",
        "",
        "O corvo e seu companheiro: busca gemas e itens perto de voce. Os mobs patrulham as salas e corredores.",
        nullptr};
    limparTeclado();
    while(!WindowShouldClose()) {
        comecarQuadro();
        fundoDeMenu();
        titulo("COMO JOGAR");
        for(int k = 0; linhas[k] != nullptr; k++)
            textoComSombra(linhas[k], 110, 126 + k * 30, 22, k == 0 || k == 3 || k == 7 || k == 10 || k == 12 || k == 16 ? WHITE
                                                             : Color{205, 198, 225, 255});
        rodape("ENTER ou ESC para voltar");
        terminarQuadro();
        if(voltar()) return;
    }
}

void telaItens() {
    Texture2D sprites[TOTAL_TIPOS_INIMIGO] = {graficos.zumbi, graficos.morcego[0], graficos.goblin,
                                              graficos.esqueleto, graficos.ogro, graficos.lich};
    limparTeclado();
    while(!WindowShouldClose()) {
        comecarQuadro();
        fundoDeMenu();
        titulo("ITENS, CENARIO E INIMIGOS");
        for(int i = 0; i < TOTAL_TIPOS_ITEM; i++) {
            int y = 116 + i * 36;
            Texture2D icone = graficos.itens[i];
            DrawTexturePro(icone, Rectangle{0, 0, static_cast<float>(icone.width), static_cast<float>(icone.height)},
                           Rectangle{60, static_cast<float>(y), 30, 30},
                           Vector2{0, 0}, 0, WHITE);
            textoComSombra(ITENS[i].nome, 104, y + 6, 20, Color{255, 220, 120, 255});
            textoComSombra(ITENS[i].descricao, 330, y + 8, 16, Color{205, 198, 225, 255});
        }
        textoComSombra("Itens mudam o visual do heroi: arma na mao, armadura de ferro, botas verdes e aura da furia.",
                       60, 530, 16, WHITE);
        textoComSombra("Goblins roubam itens (devolvem ao morrer) e ogros esmagam os que pisam.", 60, 556, 16, WHITE);
        textoComSombra("Paredes rachadas caem com 3 tiros, bomba ou ogro. Barris explodem. Espinhos ferem heroi e inimigos terrestres comuns.",
                       60, 582, 16, WHITE);
        for(int t = 0; t < TOTAL_TIPOS_INIMIGO; t++) {
            int x = 940, y = 120 + t * 66;
            desenharSprite(sprites[t], x, y + 52, 3, false, WHITE);
            textoComSombra(MODELOS[t].nome, x + 40, y + 6, 20, Color{255, 150, 150, 255});
            textoComSombra(TextFormat("vida %d  dano %d  armadura %d", MODELOS[t].vida, MODELOS[t].dano, MODELOS[t].armadura),
                           x + 40, y + 30, 16, Color{205, 198, 225, 255});
        }
        rodape("ENTER ou ESC para voltar");
        terminarQuadro();
        if(voltar()) return;
    }
}

void telaPontuacao() {
    const char* linhas[] = {
        "+  pontos de cada inimigo (zumbi 10, morcego 8, goblin 15, esqueleto 15, ogro 30, Lich Rei 1000)",
        "+  25 por item coletado e +50 extra por moeda",
        "+  300 por fase concluida e +50 por nivel ganho",
        "-  1 ponto a cada 10 movimentos",
        "-  200 por vida usada e 1 ponto a cada 5 segundos",
        "+  2000 por vencer o jogo",
        "+  bonus de tempo ao vencer: 2 x (1500 - segundos de jogo)",
        "",
        "O total e multiplicado pela dificuldade: Facil x1, Medio x1.5, Dificil x2.",
        "A pontuacao e o tempo aparecem no alto da tela durante o jogo, e cada",
        "partida e salva no ranking (do maior para o menor).",
        nullptr};
    limparTeclado();
    while(!WindowShouldClose()) {
        comecarQuadro();
        fundoDeMenu();
        titulo("SISTEMA DE PONTUACAO");
        for(int k = 0; linhas[k] != nullptr; k++)
            textoComSombra(linhas[k], 110, 150 + k * 38, 22, linhas[k][0] == '-' ? Color{255, 140, 140, 255}
                                                             : (linhas[k][0] == '+' ? Color{150, 240, 150, 255} : WHITE));
        rodape("ENTER ou ESC para voltar");
        terminarQuadro();
        if(voltar()) return;
    }
}

void telaDificuldade() {
    const char* nomes[3] = {"Facil", "Medio", "Dificil"};
    const char* descricao[3][2] = {
        {"3 vidas. 2 a 3 inimigos por sala, mais fracos (vida x0.8, dano x0.7).",
         "Mais itens (drop 35%), 1 armadilha por sala, inimigos voltam a cada 12s. Pontos x1."},
        {"2 vidas. 2 a 4 inimigos por sala.",
         "Drop 25%, 2 armadilhas por sala, inimigos voltam a cada 8s. Pontos x1.5."},
        {"1 vida. 3 a 5 inimigos por sala, mais fortes (vida x1.3, dano x1.3).",
         "Drop 15%, 3 armadilhas por sala, inimigos voltam a cada 6s. Pontos x2."}};
    limparTeclado();
    while(!WindowShouldClose()) {
        if(IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) aplicarDificuldade(dificuldadeAtual % 3 + 1);
        if(IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) aplicarDificuldade((dificuldadeAtual + 1) % 3 + 1);
        for(int d = 1; d <= 3; d++)
            if(IsKeyPressed(KEY_ZERO + d) || IsKeyPressed(KEY_KP_0 + d)) aplicarDificuldade(d);

        comecarQuadro();
        fundoDeMenu();
        titulo("DIFICULDADE");
        for(int d = 1; d <= 3; d++) {
            int y = 130 + (d - 1) * 140;
            Rectangle r = {200, static_cast<float>(y), 880, 120};
            bool atual = (d == dificuldadeAtual);
            DrawRectangleRounded(r, 0.15f, 8, atual ? Color{90, 60, 150, 240} : Color{30, 24, 48, 220});
            if(atual) DrawRectangleRoundedLinesEx(r, 0.15f, 8, 3, Color{255, 210, 90, 255});
            textoComSombra(TextFormat("%d - %s", d, nomes[d - 1]), 230, y + 14, 30, WHITE);
            textoComSombra(descricao[d - 1][0], 230, y + 56, 20, Color{215, 205, 235, 255});
            textoComSombra(descricao[d - 1][1], 230, y + 84, 20, Color{215, 205, 235, 255});
        }
        textoComSombra("Muda com a dificuldade: vidas, quantidade e forca dos inimigos, itens, armadilhas e pontos.",
                       200, 560, 18, Color{200, 190, 230, 255});
        rodape("Setas ou 1-3 para escolher  |  ENTER ou ESC para voltar");
        terminarQuadro();
        if(IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_SPACE) ||
           IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) return;
    }
}

void telaRanking() {
    vector<RegistroRanking> registros = carregarRanking();
    ordenarRanking(registros);
    const int colunas[7] = {110, 170, 400, 520, 660, 800, 900};
    const char* cabecalho[7] = {"#", "Jogador", "Pontos", "Dific.", "Resultado", "Tempo", "Data"};
    limparTeclado();
    while(!WindowShouldClose()) {
        comecarQuadro();
        fundoDeMenu();
        titulo("RANKING");
        for(int c = 0; c < 7; c++) textoComSombra(cabecalho[c], colunas[c], 120, 22, Color{255, 210, 90, 255});
        if(registros.empty()) textoComSombra("Nenhuma partida registrada.", 170, 170, 22, WHITE);
        for(size_t i = 0; i < registros.size() && i < 14; i++) {
            const RegistroRanking& r = registros[i];
            int y = 160 + static_cast<int>(i) * 34;
            Color cor = (i == 0) ? Color{255, 220, 80, 255} : (i < 3 ? Color{220, 220, 240, 255} : Color{190, 180, 215, 255});
            textoComSombra(TextFormat("%d", static_cast<int>(i) + 1), colunas[0], y, 20, cor);
            textoComSombra(r.jogador.c_str(), colunas[1], y, 20, cor);
            textoComSombra(TextFormat("%d", r.pontuacao), colunas[2], y, 20, cor);
            textoComSombra(r.dificuldade.c_str(), colunas[3], y, 20, cor);
            textoComSombra(r.resultado.c_str(), colunas[4], y, 20, cor);
            textoComSombra(formatarTempo(r.tempo).c_str(), colunas[5], y, 20, cor);
            textoComSombra(r.data.c_str(), colunas[6], y, 20, cor);
        }
        rodape("ENTER ou ESC para voltar");
        terminarQuadro();
        if(voltar()) return;
    }
}

// ============================ ANTES E DEPOIS DO JOGO ======================

// Devolve true se o jogador quer comecar, false se voltou (ESC).
bool telaIntro() {
    limparTeclado();
    while(!WindowShouldClose()) {
        comecarQuadro();
        fundoDeMenu();
        baloesDoMago({"Saudacoes, guerreiro! Sou Eldrin, o mago.",
                      "O Lich Rei despertou nas profundezas da Masmorra de Valdur.",
                      "Desca as 3 fases, encontre as chaves e derrote-o.",
                      "Fale comigo (E) no inicio de cada fase para abrir o caminho."}, 140);
        if(fmod(GetTime(), 1.0) < 0.7) rodape("Pressione ENTER para comecar  |  ESC para voltar");
        terminarQuadro();
        if(IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_E)) return true;
        if(IsKeyPressed(KEY_ESCAPE)) return false;
    }
    return false;
}

// Devolve o nome digitado (sem espacos nas pontas), ou "" se apertou ESC.
string pedirNome() {
    string nome;
    limparTeclado();
    while(!WindowShouldClose()) {
        int letra = GetCharPressed();
        while(letra > 0) {
            if(letra >= 32 && letra < 127 && letra != ';' && nome.size() < 15) nome += static_cast<char>(letra);
            letra = GetCharPressed();
        }
        if(IsKeyPressed(KEY_BACKSPACE) && !nome.empty()) nome.pop_back();

        comecarQuadro();
        fundoDeMenu();
        titulo("NOVA PARTIDA");
        textoComSombra("Digite seu nome (ate 15 caracteres, sem ponto e virgula):", 420, 260, 22,
                       Color{200, 190, 230, 255});
        Rectangle caixaNome = {420, 300, 420, 44};
        DrawRectangleRounded(caixaNome, 0.2f, 6, Color{30, 24, 48, 240});
        DrawRectangleRoundedLinesEx(caixaNome, 0.2f, 6, 2, Color{255, 210, 90, 255});
        string mostrado = nome + (fmod(GetTime(), 1.0) < 0.5 ? "_" : "");
        DrawText(mostrado.c_str(), 434, 310, 26, WHITE);
        rodape("ENTER para confirmar  |  ESC para voltar");
        terminarQuadro();

        if(IsKeyPressed(KEY_ESCAPE)) return "";
        if(IsKeyPressed(KEY_ENTER)) {
            size_t inicio = nome.find_first_not_of(' ');
            if(inicio != string::npos) return nome.substr(inicio, nome.find_last_not_of(' ') - inicio + 1);
        }
    }
    return "";
}

// Devolve 'R' (jogar de novo) ou 'M' (voltar ao menu).
char telaFimDeJogo(const RegistroRanking& registro, Situacao situacao, int fase, bool salvo) {
    limparTeclado();
    while(!WindowShouldClose()) {
        comecarQuadro();
        fundoDeMenu();
        if(situacao == VENCEU) baloesDoMago({"Voce derrotou o Lich Rei e libertou a masmorra!", "Uma lenda nasceu."}, 120);
        else if(situacao == DESISTIU) baloesDoMago({"Voltando tao cedo?", "A masmorra continua esperando..."}, 120);
        else baloesDoMago({TextFormat("Voce caiu na fase %d...", fase), "A masmorra venceu desta vez."}, 120);

        int x = 420, y = 300;
        textoComSombra(TextFormat("Jogador: %s", registro.jogador.c_str()), x, y, 24, WHITE);
        textoComSombra(TextFormat("Pontuacao final: %d", registro.pontuacao), x, y + 36, 34, Color{255, 220, 80, 255});
        textoComSombra(TextFormat("Tempo: %s     Nivel: %d     Dificuldade: %s", formatarTempo(registro.tempo).c_str(),
                                  registro.nivel, registro.dificuldade.c_str()), x, y + 84, 22, WHITE);
        if(salvo) textoComSombra(TextFormat("Partida salva em %s.", ARQUIVO_RANKING), x, y + 130, 22,
                                 Color{140, 240, 140, 255});
        else textoComSombra("Erro ao salvar o ranking. Verifique a permissao de escrita na pasta.", x, y + 130, 22,
                            Color{255, 120, 120, 255});
        textoComSombra("R - Jogar de novo        M - Voltar ao menu", x, y + 180, 24, WHITE);
        terminarQuadro();

        if(IsKeyPressed(KEY_R)) return 'R';
        if(IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE)) return 'M';
    }
    return 'M';
}

// ================================== JOGO ==================================

void desenharTransicao(const Partida& p, Situacao transicao, double transicaoAte) {
    float t = static_cast<float>(1.0 - (transicaoAte - GetTime()) / 2.5);
    DrawRectangle(0, 0, TELA_LARGURA, TELA_ALTURA, Color{0, 0, 0, static_cast<unsigned char>(min(1.0f, t * 1.5f) * 200)});
    if(transicao == FASE_CONCLUIDA) {
        textoCentralizado(TextFormat("FASE %d CONCLUIDA!", p.fase), TELA_LARGURA / 2, 290, 56, Color{255, 210, 90, 255});
        textoCentralizado(TextFormat("Descendo para: %s", TEMAS[p.fase].nome), TELA_LARGURA / 2, 370, 26, WHITE);
    }
    else if(transicao == VENCEU) {
        textoCentralizado("O LICH REI FOI DERROTADO!", TELA_LARGURA / 2, 290, 56, Color{255, 210, 90, 255});
        textoCentralizado("A masmorra esta livre!", TELA_LARGURA / 2, 370, 26, WHITE);
    }
    else {
        textoCentralizado("VOCE MORREU", TELA_LARGURA / 2, 290, 60, Color{240, 70, 70, 255});
        textoCentralizado("Suas vidas acabaram...", TELA_LARGURA / 2, 370, 26, WHITE);
    }
}

// Joga uma fase inteira. Devolve FASE_CONCLUIDA, VENCEU, SEM_VIDAS ou DESISTIU.
Situacao jogar(Partida& p, int fase) {
    iniciarFase(p, fase);
    tocarMusica(fase == TOTAL_FASES ? "boss.mp3" : "musica.mp3");
    Situacao transicao = JOGANDO;          // fase concluida / vitoria / morte em exibicao
    double transicaoAte = 0;
    limparTeclado();

    while(!WindowShouldClose()) {
        float dt = min(GetFrameTime(), 0.05f);
        if(transicao == JOGANDO) {
            if(IsKeyPressed(KEY_ESCAPE)) return DESISTIU;
            Comandos c = p.automatico ? decidirIA(p) : lerTeclado();
            if(p.automatico) c.pausar = IsKeyPressed(KEY_P);
            Situacao s = atualizarJogo(p, c, dt);
            if(s != JOGANDO) {
                transicao = s;
                transicaoAte = GetTime() + 2.5;
                if(s == FASE_CONCLUIDA || s == VENCEU) {
                    p.fasesConcluidas++;
                    tocarSom(SOM_VITORIA);
                }
            }
        }
        else if(GetTime() >= transicaoAte) {
            return transicao;
        }

        comecarQuadro();
        ClearBackground(BLACK);
        desenharPartida(p);
        if(transicao != JOGANDO) desenharTransicao(p, transicao, transicaoAte);
        terminarQuadro();
    }
    return DESISTIU;
}

bool gravarPartida(const RegistroRanking& registro) {
    return salvarRanking(registro);
}

void jogarCampanha(bool modoAutomatico = false) {
    RegistroRanking registro;
    if(modoAutomatico) {
        registro.jogador = "CPU";
    }
    else {
        if(!telaIntro()) return;
        registro.jogador = pedirNome();
        if(registro.jogador.empty()) return;
    }

    bool jogarDeNovo = true;
    while(jogarDeNovo) {
        jogarDeNovo = false;
        // PONTEIRO: a partida e grande (mapas da fase), entao fica na memoria dinamica.
        Partida* partida = novaPartida(modoAutomatico);

        int fase = 1;
        Situacao situacao = JOGANDO;
        while(fase <= TOTAL_FASES) {
            situacao = jogar(*partida, fase);
            if(situacao != FASE_CONCLUIDA) break;
            fase++;
        }
        pararMusica();

        registro.dificuldade = nomeDificuldade();
        registro.resultado = situacao == VENCEU ? "Vitoria" : (situacao == DESISTIU ? "Desistiu" : "Derrota");
        registro.pontuacao = calcularPontuacao(*partida, situacao == VENCEU);
        registro.tempo = static_cast<int>(partida->relogio);
        registro.nivel = partida->jogador.nivel;
        delete partida;

        if(WindowShouldClose()) return;          // fechou a janela no meio do jogo
        bool salvo = gravarPartida(registro);
        jogarDeNovo = (telaFimDeJogo(registro, situacao, fase, salvo) == 'R');
    }
}

// ================================== MENU ==================================

const char* OPCOES_MENU[] = {"Jogar", "Computador joga sozinho", "Como jogar", "Itens e inimigos",
                             "Sistema de pontuacao", "Dificuldade", "Ranking", "Sair"};
const int NUMERO_OPCAO[] = {1, 2, 3, 4, 5, 6, 7, 0};
const int TOTAL_OPCOES = 8;

// Devolve o numero da opcao escolhida (0 = Sair).
int telaMenu() {
    static int selecionada = 0;
    limparTeclado();
    while(!WindowShouldClose()) {
        if(IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) selecionada = (selecionada + 1) % TOTAL_OPCOES;
        if(IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) selecionada = (selecionada + TOTAL_OPCOES - 1) % TOTAL_OPCOES;
        bool escolheu = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
        for(int k = 0; k < TOTAL_OPCOES; k++)
            if(IsKeyPressed(KEY_ZERO + NUMERO_OPCAO[k]) || IsKeyPressed(KEY_KP_0 + NUMERO_OPCAO[k])) {
                selecionada = k;
                escolheu = true;
            }

        comecarQuadro();
        fundoDeMenu();
        textoCentralizado("MASMORRA DE VALDUR", TELA_LARGURA / 2 + 4, 64, 72, Color{80, 30, 120, 255});
        textoCentralizado("MASMORRA DE VALDUR", TELA_LARGURA / 2, 60, 72, Color{255, 210, 90, 255});
        textoCentralizado("um roguelike de magia e masmorras", TELA_LARGURA / 2, 140, 22, Color{200, 180, 240, 255});
        desenharSprite(graficos.mago, 230, 560 + sinf(static_cast<float>(GetTime()) * 2) * 6, 12, false, WHITE);
        desenharSprite(graficos.lich, 1050, 560 + sinf(static_cast<float>(GetTime()) * 2 + 1) * 6, 12, true, WHITE);
        for(int k = 0; k < TOTAL_OPCOES; k++) {
            int y = 210 + k * 50;
            bool marcada = (k == selecionada);
            Rectangle r = {TELA_LARGURA / 2.0f - 220, static_cast<float>(y), 440, 42};
            DrawRectangleRounded(r, 0.3f, 6, marcada ? Color{90, 60, 150, 240} : Color{30, 24, 48, 200});
            if(marcada) DrawRectangleRoundedLinesEx(r, 0.3f, 6, 2, Color{255, 210, 90, 255});
            string texto = to_string(NUMERO_OPCAO[k]) + " - " + OPCOES_MENU[k];
            if(NUMERO_OPCAO[k] == 6) texto += ": " + nomeDificuldade();
            textoCentralizado(texto.c_str(), TELA_LARGURA / 2, y + 11, 22, marcada ? WHITE : Color{190, 180, 215, 255});
        }
        rodape("Setas/W S para escolher, ENTER para confirmar  |  F11 tela cheia");
        terminarQuadro();

        if(escolheu) return NUMERO_OPCAO[selecionada];
    }
    return 0;
}

// ================================== MAIN ==================================

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(TELA_LARGURA, TELA_ALTURA, "Masmorra de Valdur");
    SetWindowMinSize(640, 360);
    SetExitKey(KEY_NULL);                 // ESC nao fecha a janela; volta ao menu
    SetTargetFPS(60);
    InitAudioDevice();
    prepararSons();
    carregarGraficos();
    telaVirtual = LoadRenderTexture(TELA_LARGURA, TELA_ALTURA);
    SetTextureFilter(telaVirtual.texture, TEXTURE_FILTER_BILINEAR);
    aplicarDificuldade(dificuldadeAtual);

    while(!WindowShouldClose()) {
        int opcao = telaMenu();

        if(opcao == 1) {
            jogarCampanha();
        }
        else if(opcao == 2) {
            jogarCampanha(true);
        }
        else if(opcao == 3) {
            telaComoJogar();
        }
        else if(opcao == 4) {
            telaItens();
        }
        else if(opcao == 5) {
            telaPontuacao();
        }
        else if(opcao == 6) {
            telaDificuldade();
        }
        else if(opcao == 7) {
            telaRanking();
        }
        else if(opcao == 0) {
            break;
        }
    }

    UnloadRenderTexture(telaVirtual);
    pararMusica();
    if(sonsProntos) for(int i = 0; i < TOTAL_SONS; i++) UnloadSound(sons[i]);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
