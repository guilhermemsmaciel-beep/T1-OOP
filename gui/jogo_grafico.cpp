#include "jogo_grafico.h"
#include "excecoes.h"

#include <algorithm>
#include <cstdio>
#include <numeric>

using janela::Cor;
using janela::Tecla;

// ---------------------------------------------------------------------------
// Cores
// ---------------------------------------------------------------------------
static const Cor FUNDO      {14, 42, 54, 255};
static const Cor FUNDO_HUD  {9, 30, 39, 255};
static const Cor TEXTO_CLARO{244, 241, 232, 255};
static const Cor TEXTO_SUAVE{170, 196, 200, 255};
static const Cor TEXTO_ESCURO{20, 35, 43, 255};
static const Cor DOURADO    {242, 181, 68, 255};
static const Cor BORDA      {58, 40, 28, 255};
static const Cor GRAMA_1    {112, 170, 84, 255};
static const Cor GRAMA_2    {104, 162, 78, 255};
static const Cor AGUA_VILA  {62, 132, 200, 255};
static const Cor PEDRA      {128, 128, 120, 255};
static const Cor ARVORE     {38, 105, 55, 255};
static const Cor TRONCO     {110, 72, 42, 255};
static const Cor CEU        {178, 214, 236, 255};
static const Cor BARCO      {122, 78, 44, 255};
static const Cor PAPEL      {244, 241, 232, 255};
static const Cor VERMELHO   {214, 80, 66, 255};
static const Cor VERDE      {76, 170, 88, 255};

static Cor misturar(Cor a, Cor b, float t) {
    auto m = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(x + (y - x) * t);
    };
    return Cor{m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), 255};
}

static std::string dinheiro(float valor) {
    char buf[32];
    if (valor == static_cast<int>(valor))
        std::snprintf(buf, sizeof buf, "$%d", static_cast<int>(valor));
    else
        std::snprintf(buf, sizeof buf, "$%.2f", valor);
    return buf;
}

static void textoCentralizado(const std::string& txt, int y, int tamanho, Cor cor) {
    int x = (JogoGrafico::LARGURA_JANELA - janela::larguraTexto(txt, tamanho)) / 2;
    janela::texto(txt, x, y, tamanho, cor);
}

// Converte setas e WASD num comando do Pescador ('w', 'a', 's', 'd')
static char comandoDe(Tecla tecla) {
    switch (tecla) {
        case Tecla::W: case Tecla::Cima: return 'w';
        case Tecla::A: case Tecla::Esquerda: return 'a';
        case Tecla::S: case Tecla::Baixo: return 's';
        case Tecla::D: case Tecla::Direita: return 'd';
        default: return 0;
    }
}

// Painéis só de leitura fecham com ENTER, ESC ou espaço (assim segurar
// uma tecla de andar não fecha o painel no mesmo instante em que ele abre)
static bool teclaDeFechar(Tecla tecla) {
    return tecla == Tecla::Enter || tecla == Tecla::Esc || tecla == Tecla::Espaco;
}

// ---------------------------------------------------------------------------
// Preparação e loop principal
// ---------------------------------------------------------------------------
JogoGrafico::JogoGrafico(Pescador& p)
    : player(p), peixeFisgado(Vector2(), Dificuldade::Easy), bonusIsca(0),
      tela(Tela::Inicio), dia(1), venceu(false), sair(false),
      tempoPeixes(0), tempoFisgada(0), rng(std::random_device{}()) {}

void JogoGrafico::preparar() {
    mapa = std::make_unique<Mapa>(player);
    mapa->loadMapas({"assets/mapas/vila.txt", "assets/mapas/lago.txt"});
    mapa->changeMapa("vila");
    npc = std::make_unique<Npc>(mapa->localizarObjeto('N'), "Seu Ze");

    // Catálogo da loja: cada oferta guarda uma LAMBDA que fabrica o item
    ofertas = {
        {"Vara de Carbono", 40, 6, []() {
             return std::make_unique<Rod>("Vara de Carbono",
                 "Leve e resistente. Alcanca as tilapias do meio do lago.", 40, 6, 10);
         }},
        {"Vara Lendaria", 150, 9, []() {
             return std::make_unique<Rod>("Vara Lendaria",
                 "Dizem que com ela da para pescar ate o Dourado.", 150, 9, 14);
         }},
        {"Minhoca x5", 5, 0, []() {
             return std::make_unique<Isca>("Minhoca",
                 "Isca simples. Aumenta um pouco a zona de fisgada.", 5, 2, 5);
         }},
        {"Isca Artificial x3", 20, 0, []() {
             return std::make_unique<Isca>("Isca Artificial",
                 "Brilha na agua. Aumenta bastante a zona de fisgada.", 20, 5, 3);
         }},
    };
}

void JogoGrafico::rodar() {
    janela::abrir(LARGURA_JANELA, ALTURA_JANELA, "Fishz");

    const Tecla teclas[] = {
        Tecla::W, Tecla::A, Tecla::S, Tecla::D,
        Tecla::Cima, Tecla::Baixo, Tecla::Esquerda, Tecla::Direita,
        Tecla::Espaco, Tecla::Enter, Tecla::Esc, Tecla::Backspace,
        Tecla::E, Tecla::I, Tecla::Q, Tecla::N,
        Tecla::Num1, Tecla::Num2, Tecla::Num3, Tecla::Num4, Tecla::F12,
    };

    while (!sair && !janela::deveFechar()) {
        int c;
        while ((c = janela::proximoCaractere()) != 0)
            processarCaractere(c);

        for (Tecla t : teclas)
            if (janela::apertou(t)) processarTecla(t);

        atualizar(janela::tempoDoQuadro());

        janela::comecarDesenho(FUNDO);
        desenhar();
        janela::terminarDesenho();
    }
    janela::fechar();
}

JogoGrafico::Tela JogoGrafico::getTela() const {
    return tela;
}

// ---------------------------------------------------------------------------
// Entrada
// ---------------------------------------------------------------------------
void JogoGrafico::processarCaractere(int c) {
    if (tela == Tela::Inicio && c >= 32 && c < 127 && nomeDigitado.size() < 16)
        nomeDigitado.push_back(static_cast<char>(c));
}

void JogoGrafico::processarTecla(Tecla tecla) {
    if (tecla == Tecla::F12) {
        janela::salvarPrint("fishz_print.png");
        mensagem = "Print salvo em fishz_print.png";
        return;
    }

    switch (tela) {
        case Tela::Inicio:
            if (tecla == Tecla::Backspace && !nomeDigitado.empty())
                nomeDigitado.pop_back();
            else if (tecla == Tecla::Enter && !nomeDigitado.empty())
                comecar();
            break;

        case Tela::Vila:
            if (char c = comandoDe(tecla)) andarNaVila(c);
            else if (tecla == Tecla::I) abrirInventario();
            else if (tecla == Tecla::Q) sair = true;
            break;

        case Tela::Lago:
            if (char c = comandoDe(tecla)) {
                player.atualizarPos(c, mapa->getMapa(), '~');
                tentarFisgar();
            } else if (tecla == Tecla::E || tecla == Tecla::Esc) {
                voltarParaVila("De volta a vila.");
            }
            break;

        case Tela::Fisgada:
            if (tecla == Tecla::Espaco && fisgada)
                terminarFisgada(fisgada->dentroDaZona());
            break;

        case Tela::Painel: {
            auto acao = painel.aoApertar;  // cópia: a ação pode trocar o painel
            if (acao) acao(tecla);
            break;
        }

        case Tela::Fim:
            if (tecla == Tecla::Enter || tecla == Tecla::Esc) sair = true;
            break;
    }
}

void JogoGrafico::atualizar(float dt) {
    if (tela == Tela::Lago) {
        tempoPeixes += dt;
        if (tempoPeixes >= 0.4f) {
            tempoPeixes = 0;
            mapa->fishSwim();
            tentarFisgar();
        }
        if (tela == Tela::Lago && mapa->quantidadePeixes() == 0)
            voltarParaVila("O lago ficou vazio por hoje. Volte amanha.");
    } else if (tela == Tela::Fisgada && fisgada) {
        tempoFisgada += dt * 1000.0f;
        while (fisgada && tempoFisgada >= fisgada->getIntervaloMs()) {
            tempoFisgada -= fisgada->getIntervaloMs();
            fisgada->avancar();
            if (fisgada->esgotou()) terminarFisgada(false);
        }
    }
}

// ---------------------------------------------------------------------------
// Ações do jogo
// ---------------------------------------------------------------------------
void JogoGrafico::comecar() {
    player.setNome(nomeDigitado);
    player.addRod(std::make_unique<Rod>());
    player.addIsca(std::make_unique<Isca>("Minhoca",
        "Isca simples. Aumenta um pouco a zona de fisgada.", 5, 2, 5));

    mapa->changeMapa("vila");
    player.setPos(mapa->getSpawn());
    mensagem = "Va ate o lago (O) para pescar, ou fale com o Seu Ze (N).";

    abrirPainel("Bem-vindo ao Fishz, " + player.getNome() + "!",
                {"Voce ganhou uma Vara de Bambu e 5 minhocas.",
                 "",
                 "Objetivo: pescar um DOURADO, que vive no fundo do lago.",
                 "- Ir ao lago gasta energia. Durma em casa (H) para recuperar.",
                 "- Ao dormir, um dia passa e os peixes guardados envelhecem.",
                 "- Venda no mercado ($), compre na loja (L), fale com o Seu Ze (N)."},
                "[ENTER] continuar",
                [this](Tecla t) { if (teclaDeFechar(t)) fecharPainel(); });
}

void JogoGrafico::andarNaVila(char comando) {
    Vector2 anterior = player.getPos();
    player.atualizarPos(comando, mapa->getMapa());

    char objeto = mapa->objetoEm(player.getPos());
    if (objeto == '\0') return;

    // ao interagir, o jogador volta um passo para não entrar de novo
    player.setPos(anterior);
    switch (objeto) {
        case 'O': irPescar(); break;
        case '$': abrirMercado(); break;
        case 'L': abrirLoja(); break;
        case 'H': dormir(); break;
        case 'N': abrirNpc(); break;
    }
}

void JogoGrafico::irPescar() {
    try {
        player.gastarEnergia(CUSTO_PESCA);
    } catch (const SemEnergiaException& e) {
        mensagem = std::string(e.what()) + " Durma em casa (H).";
        return;
    }

    posNaVila = player.getPos();
    mapa->changeMapa("lago");
    mapa->spawnPeixes();
    player.setPos(mapa->getSpawn());
    player.setAncora(mapa->getSpawn());
    tempoPeixes = 0;
    tela = Tela::Lago;
    mensagem = "Encoste o anzol em um peixe para fisga-lo.";
}

void JogoGrafico::voltarParaVila(const std::string& aviso) {
    mapa->changeMapa("vila");
    player.setPos(posNaVila);
    tela = Tela::Vila;
    mensagem = aviso;
}

void JogoGrafico::tentarFisgar() {
    if (!mapa->pescarPeixeEm(player.getPos(), peixeFisgado)) return;

    bonusIsca = player.usarIsca();
    fisgada = std::make_unique<Fisgada>(peixeFisgado.getDificuldade(), bonusIsca, rng);
    tempoFisgada = 0;
    tela = Tela::Fisgada;
}

void JogoGrafico::terminarFisgada(bool acertou) {
    fisgada.reset();
    tela = Tela::Lago;
    const std::string nome = peixeFisgado.getNome();

    if (!acertou) {
        mensagem = "O " + nome + " escapou!";
    } else {
        try {
            player.guardarPeixe(peixeFisgado);
            mensagem = "Voce pescou um " + nome + "! (vale " +
                       dinheiro(peixeFisgado.getValor()) + ")";
            if (peixeFisgado.getDificuldade() == Dificuldade::Hard) {
                venceu = true;
                tela = Tela::Fim;
                return;
            }
        } catch (const EstoqueCheioException& e) {
            mensagem = std::string(e.what()) + " O " + nome + " escapou.";
        }
    }

    if (mapa->quantidadePeixes() == 0)
        voltarParaVila(mensagem + " O lago ficou vazio por hoje.");
}

void JogoGrafico::abrirPainel(const std::string& titulo, const std::vector<std::string>& linhas,
                              const std::string& rodape,
                              std::function<void(Tecla)> aoApertar) {
    painel = Painel{titulo, linhas, rodape, std::move(aoApertar)};
    tela = Tela::Painel;
}

void JogoGrafico::fecharPainel() {
    tela = Tela::Vila;
}

void JogoGrafico::abrirMercado() {
    const auto& estoque = player.getEstoque();
    if (estoque.empty()) {
        abrirPainel("Mercado", {"Voce nao tem nenhum peixe para vender. Va pescar!"},
                    "[ENTER] continuar", [this](Tecla t) { if (teclaDeFechar(t)) fecharPainel(); });
        return;
    }

    std::vector<std::string> linhas;
    for (const auto& peixe : estoque)
        linhas.push_back(peixe.getNome() + " (" + validadeToString(peixe.getValidade()) +
                         ") - " + dinheiro(peixe.getPrecoVenda()));

    // LAMBDA com std::accumulate: total que o estoque vale agora
    float total = std::accumulate(estoque.begin(), estoque.end(), 0.0f,
                                  [](float soma, const Peixe& p) { return soma + p.getPrecoVenda(); });
    linhas.push_back("");
    linhas.push_back("Total: " + dinheiro(total));
    if (unsigned int podres = player.contarPodres())
        linhas.push_back(std::to_string(podres) + " peixe(s) podre(s) vao para o lixo.");

    abrirPainel("Mercado", linhas, "[S] vender tudo     [ESC] sair", [this](Tecla t) {
        if (t == Tecla::S) {
            float ganho = player.venderEstoque();
            mensagem = "Voce vendeu o estoque por " + dinheiro(ganho) + ".";
            fecharPainel();
        } else if (t == Tecla::Esc || t == Tecla::N) {
            mensagem = "Volte quando quiser vender.";
            fecharPainel();
        }
    });
}

void JogoGrafico::abrirLoja() {
    std::vector<std::string> linhas;
    linhas.push_back("Carteira: " + dinheiro(player.getCarteira()));
    linhas.push_back("");
    for (unsigned int i = 0; i < ofertas.size(); i++) {
        std::string linha = "[" + std::to_string(i + 1) + "] " + ofertas[i].nome + " - " +
                            dinheiro(ofertas[i].preco);
        if (ofertas[i].profundidade > 0)
            linha += "  (profundidade " + std::to_string(ofertas[i].profundidade) + ")";
        linhas.push_back(linha);
    }

    abrirPainel("Loja", linhas, "[1-4] comprar     [ESC] sair", [this](Tecla t) {
        int escolha = -1;
        if (t == Tecla::Num1) escolha = 0;
        else if (t == Tecla::Num2) escolha = 1;
        else if (t == Tecla::Num3) escolha = 2;
        else if (t == Tecla::Num4) escolha = 3;
        else if (t == Tecla::Esc) {
            mensagem = "Volte sempre!";
            fecharPainel();
            return;
        }
        if (escolha < 0) return;

        const Oferta& oferta = ofertas[escolha];
        const Rod* atual = player.getRod();
        if (oferta.profundidade > 0 && atual != nullptr &&
            atual->getDepthLimit() >= oferta.profundidade) {
            mensagem = "Voce ja tem uma vara igual ou melhor que essa.";
        } else {
            try {
                player.comprar(oferta.criar());
                mensagem = "Voce comprou: " + oferta.nome + "!";
            } catch (const SaldoInsuficienteException& e) {
                mensagem = e.what();
            }
        }
        fecharPainel();
    });
}

void JogoGrafico::abrirNpc() {
    const std::string nome = npc->getNome();
    std::vector<std::string> linhas = {"\"" + npc->fala() + "\""};

    if (!npc->temMissao()) {
        mensagem = "Voce ja ajudou o " + nome + " com tudo.";
        abrirPainel(nome, linhas, "[ENTER] continuar", [this](Tecla t) { if (teclaDeFechar(t)) fecharPainel(); });
        return;
    }

    const Missao& missao = npc->missaoAtual();
    unsigned int tenho = player.contarPeixes(missao.tipo);
    linhas.push_back("");
    linhas.push_back("Missao: " + missao.pedido);
    linhas.push_back("Recompensa: " + dinheiro(missao.recompensa));
    linhas.push_back("Voce tem " + std::to_string(tenho) + "/" +
                     std::to_string(missao.quantidade) + " (peixes podres nao contam)");

    if (tenho < missao.quantidade) {
        mensagem = "Missao do " + nome + ": " + missao.pedido;
        abrirPainel(nome, linhas, "[ENTER] continuar", [this](Tecla t) { if (teclaDeFechar(t)) fecharPainel(); });
        return;
    }

    abrirPainel(nome, linhas, "[S] entregar os peixes     [ESC] depois", [this, nome](Tecla t) {
        if (t == Tecla::S) {
            const Missao& m = npc->missaoAtual();
            float recompensa = m.recompensa;
            player.entregarPeixes(m.tipo, m.quantidade);
            player.receber(recompensa);
            npc->concluirMissao();
            mensagem = "Missao concluida! O " + nome + " te pagou " + dinheiro(recompensa) + ".";
            fecharPainel();
        } else if (t == Tecla::Esc || t == Tecla::N) {
            mensagem = "O " + nome + " vai esperar.";
            fecharPainel();
        }
    });
}

void JogoGrafico::abrirInventario() {
    std::vector<std::string> linhas;
    if (const Rod* rod = player.getRod())
        linhas.push_back("Vara: " + rod->getNome() + " (profundidade " +
                         std::to_string(rod->getDepthLimit()) + ", alcance " +
                         std::to_string(rod->getDistanceLimit()) + ")");
    linhas.push_back("Iscas: " + std::to_string(player.getTotalIscas()) +
                     "     Carteira: " + dinheiro(player.getCarteira()));
    linhas.push_back("");
    linhas.push_back("Estoque (" + std::to_string(player.getEstoque().size()) + "/" +
                     std::to_string(Pescador::CAPACIDADE_ESTOQUE) + "):");

    // LAMBDA: estoque ordenado do peixe mais valioso para o menos valioso
    std::vector<Peixe> ordenado = player.getEstoque();
    std::sort(ordenado.begin(), ordenado.end(), [](const Peixe& a, const Peixe& b) {
        return a.getPrecoVenda() > b.getPrecoVenda();
    });
    if (ordenado.empty()) linhas.push_back("  vazio");
    for (const auto& peixe : ordenado)
        linhas.push_back("  " + peixe.getNome() + " (" + validadeToString(peixe.getValidade()) +
                         ") - " + dinheiro(peixe.getPrecoVenda()));

    abrirPainel("Inventario", linhas, "[ENTER] continuar", [this](Tecla t) { if (teclaDeFechar(t)) fecharPainel(); });
}

void JogoGrafico::dormir() {
    dia++;
    player.descansar();
    player.envelhecerEstoque();  // a noite passa e os peixes guardados envelhecem

    mensagem = "Voce dormiu. Bom dia! Comecou o dia " + std::to_string(dia) + ".";
    if (unsigned int podres = player.contarPodres())
        mensagem += " " + std::to_string(podres) + " peixe(s) do estoque apodreceram.";
}

// ---------------------------------------------------------------------------
// Desenho
// ---------------------------------------------------------------------------
void JogoGrafico::desenhar() const {
    switch (tela) {
        case Tela::Inicio:
            desenharInicio();
            return;
        case Tela::Fim:
            desenharFim();
            return;
        default:
            break;
    }

    desenharHUD();
    desenharMapa();
    desenharRodape();
    if (tela == Tela::Fisgada) desenharFisgada();
    if (tela == Tela::Painel) desenharPainel();
}

void JogoGrafico::desenharInicio() const {
    // alguns peixes de enfeite
    const Cor cores[] = {{200, 210, 220, 255}, {120, 190, 120, 255}, DOURADO};
    for (int i = 0; i < 9; i++) {
        int x = 120 + i * 130;
        int y = 470 + (i % 3) * 22;
        Cor c = cores[i % 3];
        janela::elipse(x, y, 16, 9, c);
        janela::triangulo(x - 14, y, x - 28, y - 9, x - 28, y + 9, c);
    }

    textoCentralizado("FISHZ", 70, 110, DOURADO);
    textoCentralizado("um jogo de pesca em C++", 190, 24, TEXTO_SUAVE);

    textoCentralizado("Qual o nome do seu personagem?", 260, 26, TEXTO_CLARO);
    int caixaX = (LARGURA_JANELA - 480) / 2;
    janela::retanguloArredondado(caixaX, 305, 480, 56, 0.25f, PAPEL);
    janela::texto(nomeDigitado + "_", caixaX + 20, 318, 30, TEXTO_ESCURO);

    textoCentralizado(nomeDigitado.empty() ? "digite o nome" : "ENTER para comecar",
                      385, 22, DOURADO);
}

void JogoGrafico::desenharHUD() const {
    janela::retangulo(0, 0, LARGURA_JANELA, 52, FUNDO_HUD);

    int x = 20;
    const int y = 16;
    auto escrever = [&x, y](const std::string& txt, Cor cor) {
        janela::texto(txt, x, y, 20, cor);
        x += janela::larguraTexto(txt, 20) + 28;
    };

    escrever(player.getNome(), DOURADO);
    escrever("Dia " + std::to_string(dia), TEXTO_CLARO);

    // barra de energia
    janela::texto("Energia", x, y, 20, TEXTO_CLARO);
    x += janela::larguraTexto("Energia", 20) + 10;
    float fracao = static_cast<float>(player.getEnergia()) / Pescador::ENERGIA_MAX;
    janela::retangulo(x, y + 2, 120, 16, {40, 64, 74, 255});
    janela::retangulo(x, y + 2, static_cast<int>(120 * fracao), 16,
                      fracao > 0.25f ? VERDE : VERMELHO);
    x += 120 + 10;
    escrever(std::to_string(player.getEnergia()), TEXTO_CLARO);

    escrever(dinheiro(player.getCarteira()), DOURADO);
    escrever("Estoque " + std::to_string(player.getEstoque().size()) + "/" +
             std::to_string(Pescador::CAPACIDADE_ESTOQUE), TEXTO_CLARO);
    escrever("Iscas " + std::to_string(player.getTotalIscas()), TEXTO_CLARO);
    if (const Rod* rod = player.getRod())
        escrever(rod->getNome(), TEXTO_SUAVE);
}

void JogoGrafico::desenharRodape() const {
    const int y = MAPA_Y + 14 * CELULA + 16;
    if (!mensagem.empty())
        janela::texto(mensagem, MAPA_X + 4, y, 22, TEXTO_CLARO);

    std::string controles;
    if (tela == Tela::Lago || tela == Tela::Fisgada)
        controles = "[WASD / setas] mover o anzol     [E] voltar para a vila     "
                    "Lambari: cinza   Tilapia: verde   Dourado: dourado";
    else
        controles = "[WASD / setas] andar     [I] inventario     [Q] sair     "
                    "O lago   $ mercado   L loja   H casa   N Seu Ze";
    janela::texto(controles, MAPA_X + 4, y + 40, 18, TEXTO_SUAVE);
}

void JogoGrafico::desenharMapa() const {
    const auto& grid = mapa->getMapa();
    const bool lago = (mapa->getCurrentID() == "lago");

    for (unsigned int y = 0; y < grid.size(); y++)
        for (unsigned int x = 0; x < grid[y].size(); x++)
            desenharCelula(grid[y][x], x, y, lago);

    for (const auto& obj : mapa->getObjetos())
        desenharObjeto(obj.getSimbolo(), obj.getPos().x, obj.getPos().y);

    if (lago) {
        // limites da vara: linha tracejada na profundidade máxima e nas laterais
        if (const Rod* rod = player.getRod()) {
            Vector2 s = mapa->getSpawn();
            unsigned int fundo = s.y + rod->getDepthLimit();
            // só desenha se ainda houver água abaixo do limite (a Vara Lendária chega ao fundo)
            if (fundo + 1 < grid.size() && s.x < grid[fundo + 1].size() &&
                grid[fundo + 1][s.x] == '~') {
                int py = MAPA_Y + (fundo + 1) * CELULA;
                for (unsigned int x = 1; x + 1 < grid[fundo].size(); x += 2)
                    janela::retangulo(MAPA_X + x * CELULA, py - 2, CELULA, 3, VERMELHO);
                janela::texto("limite da vara", MAPA_X + 1 * CELULA + 6, py + 4, 18, VERMELHO);
            }
        }
        for (const auto& peixe : mapa->getPeixes())
            desenharPeixe(peixe);
    }

    desenharPescador();
}

void JogoGrafico::desenharCelula(char c, unsigned int x, unsigned int y, bool lago) const {
    const auto& grid = mapa->getMapa();
    const int px = MAPA_X + x * CELULA;
    const int py = MAPA_Y + y * CELULA;
    const int meio = CELULA / 2;

    const bool borda = (c == '+') ||
                       (c == '-' && (y == 0 || y + 1 == grid.size())) ||
                       (c == '|' && (x == 0 || x + 1 == grid[y].size()));
    if (borda) {
        janela::retangulo(px, py, CELULA, CELULA, BORDA);
        return;
    }

    if (lago) {
        const unsigned int superficie = mapa->getSpawn().y;
        if (c == '~') {
            float profundidade = (y - superficie) / 9.0f;
            janela::retangulo(px, py, CELULA, CELULA,
                              misturar({72, 152, 214, 255}, {14, 38, 86, 255}, profundidade));
            if (y == superficie)  // ondinhas na superfície
                janela::retangulo(px + 3, py + 2, CELULA - 10, 3, {160, 210, 240, 255});
            return;
        }
        janela::retangulo(px, py, CELULA, CELULA, CEU);
        if (c == '_')
            janela::retangulo(px, py + meio, CELULA, meio, BARCO);
        else if (c == '\\')
            janela::triangulo(px, py + meio, px + CELULA, py + meio, px + CELULA, py + CELULA, BARCO);
        else if (c == '/')
            janela::triangulo(px, py + meio, px + CELULA, py + meio, px, py + CELULA, BARCO);
        return;
    }

    janela::retangulo(px, py, CELULA, CELULA, (x + y) % 2 ? GRAMA_1 : GRAMA_2);
    switch (c) {
        case ' ':
            break;
        case '~':
            janela::retangulo(px, py, CELULA, CELULA, AGUA_VILA);
            janela::retangulo(px + 4, py + 8 + (x % 2) * 6, CELULA - 12, 3, {150, 200, 240, 255});
            break;
        case '#':
            janela::retangulo(px, py, CELULA, CELULA, PEDRA);
            janela::contorno(px, py, CELULA, CELULA, 2, {100, 100, 94, 255});
            break;
        case '^':
            janela::triangulo(px + meio, py + 2, px + 2, py + CELULA - 2, px + CELULA - 2,
                              py + CELULA - 2, ARVORE);
            break;
        case '|':
            janela::retangulo(px + meio - 4, py, 8, CELULA, TRONCO);
            break;
        default: {
            // letras das placas ([CASA], [MERCADO], <Seu Ze>...)
            std::string letra(1, c);
            int w = janela::larguraTexto(letra, 20);
            janela::texto(letra, px + (CELULA - w) / 2, py + 3, 20, TEXTO_ESCURO);
            break;
        }
    }
}

void JogoGrafico::desenharObjeto(char simbolo, unsigned int x, unsigned int y) const {
    const int px = MAPA_X + x * CELULA;
    const int py = MAPA_Y + y * CELULA;
    const int cx = px + CELULA / 2;
    const int cy = py + CELULA / 2;

    auto placa = [&](Cor fundo, const std::string& letra, Cor cor) {
        janela::retanguloArredondado(px + 1, py + 1, CELULA - 2, CELULA - 2, 0.35f, fundo);
        int w = janela::larguraTexto(letra, 20);
        janela::texto(letra, cx - w / 2, py + 3, 20, cor);
    };

    switch (simbolo) {
        case 'O': placa({40, 110, 190, 255}, "O", TEXTO_CLARO); break;
        case '$': placa(DOURADO, "$", TEXTO_ESCURO); break;
        case 'L': placa({128, 80, 168, 255}, "L", TEXTO_CLARO); break;
        case 'H':
            janela::retangulo(px + 4, cy - 1, CELULA - 8, CELULA / 2, {236, 222, 196, 255});
            janela::triangulo(px, cy, cx, py, px + CELULA, cy, VERMELHO);
            janela::retangulo(cx - 3, cy + 4, 6, CELULA / 2 - 5, TRONCO);
            break;
        case 'N':
            janela::retangulo(cx - 7, cy, 14, CELULA / 2, {60, 100, 170, 255});
            janela::circulo(cx, cy - 3, 7, {236, 190, 150, 255});
            janela::retangulo(cx - 9, cy - 12, 18, 4, TRONCO);
            break;
    }
}

void JogoGrafico::desenharPeixe(const Peixe& peixe) const {
    const int cx = MAPA_X + peixe.getPos().x * CELULA + CELULA / 2;
    const int cy = MAPA_Y + peixe.getPos().y * CELULA + CELULA / 2;
    const bool direita = (peixe.getSimbolo() == '>');

    Cor cor{200, 210, 220, 255};
    if (peixe.getDificuldade() == Dificuldade::Medium) cor = {120, 196, 120, 255};
    if (peixe.getDificuldade() == Dificuldade::Hard) cor = DOURADO;

    const int lado = direita ? -1 : 1;  // a cauda fica atrás do peixe
    janela::triangulo(cx + lado * 7, cy, cx + lado * 14, cy - 7, cx + lado * 14, cy + 7, cor);
    janela::elipse(cx, cy, 10, 6, cor);
    janela::circulo(cx - lado * 5, cy - 1, 1.8f, TEXTO_ESCURO);
}

void JogoGrafico::desenharPescador() const {
    Vector2 p = player.getPos();

    if (mapa->getCurrentID() == "lago") {
        // o pescador fica no barco, e a linha desce até o anzol
        Vector2 s = mapa->getSpawn();
        const int bx = MAPA_X + s.x * CELULA + CELULA / 2;
        const int by = MAPA_Y + (s.y - 1) * CELULA + 6;
        janela::circulo(bx, by, 7, {235, 120, 40, 255});

        const int ax = MAPA_X + p.x * CELULA + CELULA / 2;
        const int ay = MAPA_Y + p.y * CELULA + CELULA / 2;
        janela::linha(bx, by, ax, ay, 2, {235, 235, 235, 255});
        janela::circulo(ax, ay, 5, {60, 60, 66, 255});
        janela::circulo(ax, ay, 3, {210, 210, 220, 255});
        return;
    }

    const int cx = MAPA_X + p.x * CELULA + CELULA / 2;
    const int cy = MAPA_Y + p.y * CELULA + CELULA / 2;
    janela::circulo(cx, cy, 11, {150, 70, 20, 255});
    janela::circulo(cx, cy, 9, {235, 120, 40, 255});
    janela::circulo(cx - 3, cy - 2, 1.8f, TEXTO_ESCURO);
    janela::circulo(cx + 3, cy - 2, 1.8f, TEXTO_ESCURO);
}

void JogoGrafico::desenharFisgada() const {
    if (!fisgada) return;

    janela::retangulo(0, 0, LARGURA_JANELA, ALTURA_JANELA, {0, 0, 0, 150});
    const int painelX = 170, painelY = 120, painelW = LARGURA_JANELA - 340, painelH = 270;
    janela::retanguloArredondado(painelX, painelY, painelW, painelH, 0.08f, PAPEL);

    textoCentralizado("Algo mordeu a isca! E um " + peixeFisgado.getNome() + " [" +
                      dificuldadeToString(peixeFisgado.getDificuldade()) + "]",
                      painelY + 28, 28, TEXTO_ESCURO);
    textoCentralizado(bonusIsca > 0 ? "Sua isca deu +" + std::to_string(bonusIsca) +
                                          " casas na zona verde."
                                    : "Voce esta sem isca: a zona verde e menor.",
                      painelY + 72, 20, {74, 85, 90, 255});

    const unsigned int n = Fisgada::getLargura();
    const int casa = 26;
    const int barraX = (LARGURA_JANELA - static_cast<int>(n) * casa) / 2;
    const int barraY = painelY + 120;
    for (unsigned int i = 0; i < n; i++) {
        bool naZona = i >= fisgada->getZonaInicio() &&
                      i < fisgada->getZonaInicio() + fisgada->getZonaTamanho();
        janela::retangulo(barraX + i * casa, barraY, casa - 2, 40,
                          naZona ? VERDE : Cor{205, 198, 182, 255});
    }
    const int mx = barraX + fisgada->getMarcador() * casa;
    janela::retangulo(mx + 4, barraY - 12, casa - 10, 64, TEXTO_ESCURO);

    textoCentralizado("Aperte ESPACO quando o marcador estiver na zona verde!",
                      barraY + 80, 22, TEXTO_ESCURO);
}

void JogoGrafico::desenharPainel() const {
    janela::retangulo(0, 0, LARGURA_JANELA, ALTURA_JANELA, {0, 0, 0, 150});

    const int largura = 820;
    const int altura = 120 + static_cast<int>(painel.linhas.size()) * 30;
    const int x = (LARGURA_JANELA - largura) / 2;
    const int y = (ALTURA_JANELA - altura) / 2;
    janela::retanguloArredondado(x, y, largura, altura, 0.06f, PAPEL);

    janela::texto(painel.titulo, x + 32, y + 24, 30, TEXTO_ESCURO);
    int linhaY = y + 70;
    for (const auto& linha : painel.linhas) {
        janela::texto(linha, x + 32, linhaY, 20, {60, 72, 78, 255});
        linhaY += 30;
    }
    janela::texto(painel.rodape, x + 32, y + altura - 38, 20, {29, 111, 104, 255});
}

void JogoGrafico::desenharFim() const {
    textoCentralizado("PARABENS, " + player.getNome() + "!", 130, 60, DOURADO);
    textoCentralizado("Voce pescou o Dourado em " + std::to_string(dia) + " dia(s)!",
                      220, 30, TEXTO_CLARO);
    textoCentralizado("Missoes concluidas para o " + npc->getNome() + ": " +
                      std::to_string(npc->missoesConcluidas()),
                      270, 24, TEXTO_SUAVE);

    janela::elipse(LARGURA_JANELA / 2, 370, 44, 24, DOURADO);
    janela::triangulo(LARGURA_JANELA / 2 - 38, 370, LARGURA_JANELA / 2 - 74, 346,
                      LARGURA_JANELA / 2 - 74, 394, DOURADO);

    textoCentralizado("ENTER para sair", 450, 22, TEXTO_SUAVE);
}
