#ifndef JOGO_GRAFICO_H
#define JOGO_GRAFICO_H

#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "fisgada.h"
#include "janela.h"
#include "mapa.h"
#include "npc.h"
#include "pescador.h"

// Versão do Fishz com janela (raylib).
// Usa as mesmas classes da versão de terminal (Mapa, Pescador, Peixe, Fisgada,
// Npc, Rod, Isca e as exceções); só a entrada e o desenho são diferentes.
class JogoGrafico {
public:
    enum class Tela { Inicio, Vila, Lago, Fisgada, Painel, Fim };

    static const int CELULA = 26;  // tamanho de cada casa do mapa, em pixels
    static const int MAPA_X = 16;
    static const int MAPA_Y = 64;
    static const int LARGURA_JANELA = 1280;
    static const int ALTURA_JANELA = 560;

private:
    static const unsigned int CUSTO_PESCA = 20;

    // Janela de texto por cima do jogo (mercado, loja, NPC, inventário...).
    // Cada painel guarda uma LAMBDA que decide o que fazer com cada tecla.
    struct Painel {
        std::string titulo;
        std::vector<std::string> linhas;
        std::string rodape;
        std::function<void(janela::Tecla)> aoApertar;
    };

    // Item à venda na loja: a LAMBDA 'criar' fabrica o item (Rod ou Isca)
    struct Oferta {
        std::string nome;
        float preco;
        unsigned int profundidade;  // 0 = não é vara
        std::function<std::unique_ptr<Item>()> criar;
    };

    Pescador& player;
    std::unique_ptr<Mapa> mapa;
    std::unique_ptr<Npc> npc;
    std::unique_ptr<Fisgada> fisgada;
    Peixe peixeFisgado;
    unsigned int bonusIsca;
    std::vector<Oferta> ofertas;

    Tela tela;
    Painel painel;
    Vector2 posNaVila;      // para voltar ao mesmo lugar depois de pescar
    std::string nomeDigitado;
    std::string mensagem;
    unsigned int dia;
    bool venceu;
    bool sair;
    float tempoPeixes;      // acumula tempo até os peixes nadarem
    float tempoFisgada;     // acumula tempo até o marcador andar
    std::mt19937 rng;

    // Ações do jogo
    void comecar();
    void andarNaVila(char comando);
    void irPescar();
    void voltarParaVila(const std::string& aviso);
    void tentarFisgar();
    void terminarFisgada(bool acertou);
    void abrirPainel(const std::string& titulo, const std::vector<std::string>& linhas,
                     const std::string& rodape, std::function<void(janela::Tecla)> aoApertar);
    void fecharPainel();
    void abrirMercado();
    void abrirLoja();
    void abrirNpc();
    void abrirInventario();
    void dormir();

    // Desenho
    void desenharInicio() const;
    void desenharHUD() const;
    void desenharRodape() const;
    void desenharMapa() const;
    void desenharCelula(char c, unsigned int x, unsigned int y, bool lago) const;
    void desenharObjeto(char simbolo, unsigned int x, unsigned int y) const;
    void desenharPeixe(const Peixe& peixe) const;
    void desenharPescador() const;
    void desenharFisgada() const;
    void desenharPainel() const;
    void desenharFim() const;

public:
    explicit JogoGrafico(Pescador& p);

    void preparar();                     // carrega os mapas (lança ArquivoMapaException)
    void processarTecla(janela::Tecla tecla);
    void processarCaractere(int c);      // digitação do nome
    void atualizar(float dt);            // peixes nadando e marcador da fisgada
    void desenhar() const;
    void rodar();                        // abre a janela e roda o loop do jogo

    Tela getTela() const;
};

#endif
