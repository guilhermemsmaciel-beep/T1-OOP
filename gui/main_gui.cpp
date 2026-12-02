#include <iostream>

#include "excecoes.h"
#include "jogo_grafico.h"
#include "pescador.h"

// Versão com janela do Fishz (compile com: make gui)
int main() {
    Pescador player;
    JogoGrafico fishz(player);

    try {
        fishz.preparar();
    } catch (const ArquivoMapaException& e) {
        std::cerr << e.what() << std::endl;
        std::cerr << "Rode o jogo a partir da pasta raiz do projeto (make gui)." << std::endl;
        return 1;
    }

    try {
        fishz.rodar();
    } catch (const JogoException& e) {
        std::cerr << "Erro no jogo: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
