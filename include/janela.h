#ifndef JANELA_H
#define JANELA_H

#include <string>

// Camada fina sobre a raylib.
// O jogo tem a sua própria struct Vector2 (gtools.h), que tem o mesmo nome de um
// tipo da raylib. Por isso só o janela.cpp inclui raylib.h, e o resto do jogo
// desenha e lê o teclado por estas funções.
namespace janela {

struct Cor {
    unsigned char r, g, b, a;
};

enum class Tecla {
    W, A, S, D,
    Cima, Baixo, Esquerda, Direita,
    Espaco, Enter, Esc, Backspace,
    E, I, Q, N,
    Num1, Num2, Num3, Num4,
    F12
};

void abrir(int largura, int altura, const std::string& titulo);
void fechar();
bool deveFechar();

void comecarDesenho(Cor fundo);
void terminarDesenho();
float tempoDoQuadro();  // segundos desde o último quadro

bool apertou(Tecla tecla);
int proximoCaractere();  // 0 se nenhum caractere foi digitado

void retangulo(int x, int y, int w, int h, Cor cor);
void retanguloArredondado(int x, int y, int w, int h, float arredondamento, Cor cor);
void contorno(int x, int y, int w, int h, int espessura, Cor cor);
void circulo(int x, int y, float raio, Cor cor);
void elipse(int x, int y, float raioX, float raioY, Cor cor);
void triangulo(float x1, float y1, float x2, float y2, float x3, float y3, Cor cor);
void linha(int x1, int y1, int x2, int y2, float espessura, Cor cor);

void texto(const std::string& txt, int x, int y, int tamanho, Cor cor);
int larguraTexto(const std::string& txt, int tamanho);

void salvarPrint(const std::string& arquivo);

}  // namespace janela

#endif
