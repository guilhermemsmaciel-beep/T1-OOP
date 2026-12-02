#include "janela.h"
#include "raylib.h"

namespace janela {

static Color converter(Cor c) {
    return Color{c.r, c.g, c.b, c.a};
}

static int codigo(Tecla tecla) {
    switch (tecla) {
        case Tecla::W: return KEY_W;
        case Tecla::A: return KEY_A;
        case Tecla::S: return KEY_S;
        case Tecla::D: return KEY_D;
        case Tecla::Cima: return KEY_UP;
        case Tecla::Baixo: return KEY_DOWN;
        case Tecla::Esquerda: return KEY_LEFT;
        case Tecla::Direita: return KEY_RIGHT;
        case Tecla::Espaco: return KEY_SPACE;
        case Tecla::Enter: return KEY_ENTER;
        case Tecla::Esc: return KEY_ESCAPE;
        case Tecla::Backspace: return KEY_BACKSPACE;
        case Tecla::E: return KEY_E;
        case Tecla::I: return KEY_I;
        case Tecla::Q: return KEY_Q;
        case Tecla::N: return KEY_N;
        case Tecla::Num1: return KEY_ONE;
        case Tecla::Num2: return KEY_TWO;
        case Tecla::Num3: return KEY_THREE;
        case Tecla::Num4: return KEY_FOUR;
        case Tecla::F12: return KEY_F12;
    }
    return KEY_NULL;
}

void abrir(int largura, int altura, const std::string& titulo) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(largura, altura, titulo.c_str());
    SetExitKey(KEY_NULL);  // ESC fecha painéis, não o jogo
    SetTargetFPS(60);
}

void fechar() { CloseWindow(); }
bool deveFechar() { return WindowShouldClose(); }

void comecarDesenho(Cor fundo) {
    BeginDrawing();
    ClearBackground(converter(fundo));
}

void terminarDesenho() { EndDrawing(); }
float tempoDoQuadro() { return GetFrameTime(); }

bool apertou(Tecla tecla) {
    int k = codigo(tecla);
    return IsKeyPressed(k) || IsKeyPressedRepeat(k);
}

int proximoCaractere() { return GetCharPressed(); }

void retangulo(int x, int y, int w, int h, Cor cor) {
    DrawRectangle(x, y, w, h, converter(cor));
}

void retanguloArredondado(int x, int y, int w, int h, float arredondamento, Cor cor) {
    DrawRectangleRounded(Rectangle{(float)x, (float)y, (float)w, (float)h}, arredondamento, 8,
                         converter(cor));
}

void contorno(int x, int y, int w, int h, int espessura, Cor cor) {
    DrawRectangleLinesEx(Rectangle{(float)x, (float)y, (float)w, (float)h}, (float)espessura,
                         converter(cor));
}

void circulo(int x, int y, float raio, Cor cor) {
    DrawCircle(x, y, raio, converter(cor));
}

void elipse(int x, int y, float raioX, float raioY, Cor cor) {
    DrawEllipse(x, y, raioX, raioY, converter(cor));
}

void triangulo(float x1, float y1, float x2, float y2, float x3, float y3, Cor cor) {
    // a raylib só desenha triângulos em sentido anti-horário: desenha os dois sentidos
    DrawTriangle({x1, y1}, {x2, y2}, {x3, y3}, converter(cor));
    DrawTriangle({x1, y1}, {x3, y3}, {x2, y2}, converter(cor));
}

void linha(int x1, int y1, int x2, int y2, float espessura, Cor cor) {
    DrawLineEx({(float)x1, (float)y1}, {(float)x2, (float)y2}, espessura, converter(cor));
}

void texto(const std::string& txt, int x, int y, int tamanho, Cor cor) {
    DrawText(txt.c_str(), x, y, tamanho, converter(cor));
}

int larguraTexto(const std::string& txt, int tamanho) {
    return MeasureText(txt.c_str(), tamanho);
}

void salvarPrint(const std::string& arquivo) {
    TakeScreenshot(arquivo.c_str());
}

}  // namespace janela
