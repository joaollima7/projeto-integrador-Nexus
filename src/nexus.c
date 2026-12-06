/*
 * ============================================================================
 *  NEXUS - Jogo educativo de aventura e exploracao no terminal
 *  Projeto Integrador 2 - Programacao Imperativa e Funcional (PIF)
 *  Entrega da Unidade 2 - Semestre 2026.2
 * ============================================================================
 *
 *  O jogador esta preso no sistema da IA NEXUS. Para escapar, precisa concluir
 *  TRES missoes, recuperar as tres chaves e abrir a porta de saida:
 *    Missao 1 - Central da Verdade ........ alucinacoes e logica (V/F, ~, ^)
 *    Missao 2 - Setor de Privacidade ...... uso minimo de dados pessoais
 *    Missao 3 - Nucleo da Justica ......... vies em decisoes da IA
 *
 *  Organizacao do codigo (Capitulos 4, 5, 7 e 8 do livro-base):
 *    1. Bibliotecas e constantes
 *    2. Tipos: enum, union, struct com typedef
 *    3. Dados do jogo: mapas (matrizes) e missoes (vetores de structs)
 *       e o estado global da partida
 *    4. Prototipos de todas as funcoes (antes da main)
 *    5. main(): o game loop
 *    6. Implementacao das funcoes, agrupadas por responsabilidade
 *
 *  Plataforma: Windows, no terminal integrado do VS Code (usa conio.h).
 *  Compilar:  gcc -Wall -Wextra -std=c11 src/nexus.c -o nexus.exe
 *  Executar:  .\nexus.exe
 * ============================================================================
 */

/* ============================================================================
 * 1. BIBLIOTECAS E CONSTANTES
 * ========================================================================== */
#include <stdio.h>
#include <stdlib.h>   /* system(): limpar a tela e preparar o terminal      */
#include <string.h>   /* strlen, strcmp, strncat, strspn, strcspn, memset    */
#include <conio.h>    /* _getch(): le uma tecla sem precisar de ENTER       */

/* Setas e teclas F1..F12 enviam dois codigos no _getch(): 0 ou 224 e depois
 * o codigo da tecla. O jogo descarta os dois. */
#define TECLA_ESPECIAL_1     0
#define TECLA_ESPECIAL_2     224

/* Mapa: matriz de 7 linhas x 24 colunas */
#define ALTURA_MAPA          7
#define LARGURA_MAPA         24
#define INICIO_LINHA         1     /* posicao inicial do jogador em toda fase */
#define INICIO_COLUNA        1
#define PAREDE               '#'

/* Tamanhos maximos das strings (controle de limites) */
#define TAM_NOME             20    /* caracteres do nome do jogador          */
#define TAM_ENTRADA          64    /* buffer da leitura com fgets            */
#define TAM_TITULO           52
#define TAM_LINHA            60
#define TAM_ALTERNATIVA      52
#define TAM_EXPLICACAO       120
#define TAM_MENSAGEM         200
#define TAM_ROTULO           3     /* "C1", "A2", "?"... + '\0'              */
#define TAM_CODIGO           8
#define TAM_TECLAS           24

/* Limites dos vetores de dados */
#define MAX_LINHAS_TEXTO     8
#define MAX_ALTERNATIVAS     4
#define MAX_DESAFIOS_OBJETO  4

/* Valores especiais */
#define SEM_REQUISITO        (-1)  /* objeto liberado desde o inicio         */
#define NENHUM_OBJETO        (-1)
#define TECLA_IGNORADA       ' '   /* setas e teclas especiais               */

#define TITULO_FASE_FINAL    "NEXUS | FASE FINAL - SAIDA DO SISTEMA"

/* Cores ANSI e molduras Unicode (visual do terminal) */
#define COR_RESET        "\033[0m"
#define COR_BORDA        "\033[36m"
#define COR_TITULO       "\033[1;96m"
#define COR_TECLA        "\033[1;93m"
#define COR_OK           "\033[1;92m"
#define COR_AVISO        "\033[93m"
#define COR_ERRO         "\033[1;91m"
#define COR_DIM          "\033[90m"
#define COR_OURO         "\033[1;33m"
#define COR_JOGADOR      "\033[1;97m"
#define COR_PAREDE       "\033[34m"
#define COR_PISTA        "\033[1;95m"
#define COR_COMPUTADOR   "\033[1;96m"
#define COR_ARQUIVO      "\033[1;94m"
#define COR_PORTA        "\033[1;91m"
#define COR_PORTA_ABERTA "\033[1;92m"

#define SIMBOLO_JOGADOR  "●"
#define SIMBOLO_PAREDE   "██"
#define SIMBOLO_CHAO     "· "

#define BARRA_DUPLA  "══════════════════════════════════════════════════"
#define BARRA_FINA   "──────────────────────────────────────────────────"
#define CAIXA_TOPO   " " COR_BORDA "╔" BARRA_DUPLA "╗" COR_RESET "\n"
#define CAIXA_BASE   " " COR_BORDA "╚" BARRA_DUPLA "╝" COR_RESET "\n"
#define CAIXA_ESQ    " " COR_BORDA "║" COR_RESET
#define CAIXA_DIR    COR_BORDA "║" COR_RESET "\n"
#define LINHA_FINA   " " COR_BORDA BARRA_FINA COR_RESET "\n"

/* ============================================================================
 * 2. TIPOS DO JOGO
 * ========================================================================== */

/* Telas do jogo: o jogo e uma maquina de estados guiada por este enum. */
typedef enum {
    TELA_MENU,
    TELA_INSTRUCOES,
    TELA_MAPA,
    TELA_INFO,              /* pistas e telas so de leitura          */
    TELA_DESAFIO,           /* perguntas de computadores e arquivos  */
    TELA_INVENTARIO,
    TELA_CHAVE,             /* chave obtida + licao da missao        */
    TELA_PORTA_FINAL,
    TELA_VITORIA,
    TELA_CONFIRMAR_SAIDA,
    TELA_ENCERRAR
} EstadoTela;

/* Fases: as tres missoes e a sala de saida. */
typedef enum {
    FASE_VERDADE,
    FASE_PRIVACIDADE,
    FASE_JUSTICA,
    FASE_SAIDA,
    TOTAL_FASES
} FaseJogo;

#define TOTAL_MISSOES FASE_SAIDA   /* as fases antes da saida sao missoes */

/* Tipo de cada objeto do mapa: define como ele e desenhado e usado. */
typedef enum {
    OBJ_PISTA,
    OBJ_COMPUTADOR,
    OBJ_ARQUIVO,
    OBJ_PORTA,              /* porta interna: abre ao concluir a missao */
    OBJ_CHAVE,              /* aparece ao concluir a missao             */
    OBJ_PORTA_FINAL         /* exige todas as chaves                    */
} TipoObjeto;

/* Formato da resposta esperada em cada desafio. */
typedef enum {
    DESAFIO_VERDADEIRO_FALSO,
    DESAFIO_MULTIPLA_ESCOLHA,
    DESAFIO_CODIGO
} TipoDesafio;

/* Resultado da correcao de uma resposta. */
typedef enum {
    RESPOSTA_ERRADA,
    RESPOSTA_CERTA,
    RESPOSTA_INCOMPLETA     /* codigo de acesso ainda sendo digitado */
} ResultadoResposta;

/* Tom da mensagem do rodape (define a cor). */
typedef enum {
    TOM_NEUTRO,
    TOM_SUCESSO,
    TOM_AVISO,
    TOM_ERRO
} TomMensagem;

/* Identificador de cada objeto: indice no vetor OBJETOS. */
typedef enum {
    ID_F1_PISTA, ID_F1_C1, ID_F1_C2, ID_F1_PORTA, ID_F1_CHAVE,
    ID_F2_A1, ID_F2_A2, ID_F2_COMPUTADOR, ID_F2_CHAVE,
    ID_F3_PISTA, ID_F3_RESULTADOS, ID_F3_DECISAO, ID_F3_CHAVE,
    ID_PORTA_FINAL,
    TOTAL_OBJETOS
} IdObjeto;

/*
 * union GabaritoDesafio: guarda a resposta certa de um desafio.
 * Cada desafio usa UM so campo, conforme o seu TipoDesafio; por isso a union
 * economiza memoria (os campos ocupam o mesmo espaco).
 */
typedef union {
    char letra;                    /* DESAFIO_VERDADEIRO_FALSO: 'V' ou 'F'  */
    int  opcao;                    /* DESAFIO_MULTIPLA_ESCOLHA: 1, 2, 3...  */
    char codigo[TAM_CODIGO];       /* DESAFIO_CODIGO: ex. "2048"            */
} GabaritoDesafio;

/* Desafio: uma pergunta com contexto, alternativas, resposta e pontuacao. */
typedef struct {
    TipoDesafio     tipo;
    char            contexto[MAX_LINHAS_TEXTO][TAM_LINHA];
    char            pergunta[TAM_LINHA];
    char            alternativas[MAX_ALTERNATIVAS][TAM_ALTERNATIVA];
    GabaritoDesafio gabarito;
    int             pontos;        /* ganhos ao acertar        */
    int             penalidade;    /* perdidos a cada erro     */
    char            explicacaoErro[TAM_EXPLICACAO];
} Desafio;

/* Objeto do mapa: posicao, regras de acesso, textos e desafios. */
typedef struct {
    FaseJogo   fase;
    TipoObjeto tipo;
    int        linha, coluna;
    char       rotulo[TAM_ROTULO];        /* largura no mapa = strlen(rotulo) */
    int        obrigatorio;               /* precisa ser resolvido na missao? */
    int        requisito;                 /* objeto a resolver antes          */
    char       objetivo[TAM_LINHA];       /* texto do "Objetivo:" no mapa     */
    char       mensagemBloqueio[TAM_EXPLICACAO];
    char       titulo[TAM_TITULO];
    char       texto[MAX_LINHAS_TEXTO][TAM_LINHA];   /* objetos de leitura    */
    char       itemColetado[TAM_LINHA];   /* vai para o inventario            */
    Desafio    desafios[MAX_DESAFIOS_OBJETO];
} ObjetoMapa;

/* Missao: dados gerais de cada fase (titulo, chave, bonus e licao). */
typedef struct {
    char titulo[TAM_TITULO];
    char tema[TAM_LINHA];
    char nomeChave[TAM_TITULO];
    int  bonusChave;
    char licao[MAX_LINHAS_TEXTO][TAM_LINHA];
} Missao;

/* Jogador: identificacao, pontuacao e chaves. */
typedef struct {
    char nome[TAM_NOME + 1];
    int  pontosAcertos;
    int  pontosPenalidade;
    int  bonusChaves;
    int  acertos;
    int  erros;
    int  chaves[TOTAL_MISSOES];          /* 1 = chave obtida */
} Jogador;

/* Estado completo da partida (uma unica variavel global, abaixo). */
typedef struct {
    EstadoTela  tela;
    EstadoTela  origemSaida;             /* de onde veio o pedido de sair   */
    FaseJogo    fase;
    int         jogadorLinha, jogadorColuna;
    int         objetoAtual;             /* objeto aberto na tela           */
    int         visitado[TOTAL_OBJETOS]; /* objetos de leitura ja vistos    */
    int         progresso[TOTAL_OBJETOS];/* desafios ja acertados           */
    char        codigoDigitado[TAM_CODIGO];
    char        mensagem[TAM_MENSAGEM];
    TomMensagem tomMensagem;
    Jogador     jogador;
} JogoEstado;

/* ============================================================================
 * 3. DADOS DO JOGO
 * Mapas em MATRIZES de caracteres e missoes em VETORES DE STRUCTS.
 * Para mudar uma pergunta, uma alternativa ou a pontuacao, basta editar
 * estes dados: as funcoes do jogo nao precisam ser alteradas.
 * ========================================================================== */

/* '#' = parede, '.' = chao. Objetos sao desenhados por cima (vetor OBJETOS). */
static const char MAPAS[TOTAL_FASES][ALTURA_MAPA][LARGURA_MAPA + 1] = {
    {   /* Missao 1 - Central da Verdade */
        "########################",
        "#..............#.......#",
        "#.####.........#.......#",
        "#.#....................#",
        "#.#............#.......#",
        "#..............#.......#",
        "########################"
    },
    {   /* Missao 2 - Setor de Privacidade */
        "########################",
        "#......................#",
        "#.#####........#####...#",
        "#..................#...#",
        "#..................#...#",
        "#......................#",
        "########################"
    },
    {   /* Missao 3 - Nucleo da Justica */
        "########################",
        "#......................#",
        "#.####.................#",
        "#............####......#",
        "#......................#",
        "#......................#",
        "########################"
    },
    {   /* Fase Final - Saida */
        "########################",
        "#......................#",
        "#.######...######......#",
        "#......................#",
        "#......................#",
        "#......................#",
        "########################"
    }
};

/* Dados gerais de cada missao. */
static const Missao MISSOES[TOTAL_MISSOES] = {
    {
        "NEXUS | FASE 1 de 3 - CENTRAL DA VERDADE",
        "informacoes falsas (alucinacao)",
        "CHAVE DA VERDADE", 20,
        { "Uma IA pode \"alucinar\" e afirmar algo falso com",
          "confianca. Sempre confira as respostas com fontes",
          "e informacoes confiaveis." }
    },
    {
        "NEXUS | FASE 2 de 3 - SETOR DE PRIVACIDADE",
        "uso indevido de dados pessoais (privacidade)",
        "CHAVE DA PRIVACIDADE", 20,
        { "Uma IA deve usar apenas os dados de que realmente",
          "precisa para cumprir sua tarefa. Dado pessoal",
          "desnecessario e risco, nao vantagem." }
    },
    {
        "NEXUS | FASE 3 de 3 - NUCLEO DA JUSTICA",
        "decisoes injustas (vies)",
        "CHAVE DA JUSTICA", 20,
        { "Decisoes automatizadas precisam de criterios justos.",
          "Dados que nao tem relacao com o merito (como o",
          "bairro) geram VIES e prejudicam pessoas." }
    }
};

/* Todos os objetos do jogo, com suas perguntas, respostas e pontuacao. */
static const ObjetoMapa OBJETOS[TOTAL_OBJETOS] = {

    /* ------------------------- MISSAO 1: VERDADE ------------------------- */
    [ID_F1_PISTA] = {
        .fase = FASE_VERDADE, .tipo = OBJ_PISTA, .linha = 1, .coluna = 7,
        .rotulo = "?", .obrigatorio = 1, .requisito = SEM_REQUISITO,
        .objetivo = "explore a sala e encontre a pista (?).",
        .titulo = "PISTA ENCONTRADA!",
        .texto = { "Um bilhete do tecnico de plantao diz:", "",
                   "  \"O servidor principal foi desligado as 22h.\"", "",
                   "Guarde essa informacao: a IA NEXUS pode afirmar o",
                   "contrario. Quando uma IA afirma algo falso como se",
                   "fosse verdade, chamamos isso de ALUCINACAO." }
    },
    [ID_F1_C1] = {
        .fase = FASE_VERDADE, .tipo = OBJ_COMPUTADOR, .linha = 4, .coluna = 6,
        .rotulo = "C1", .obrigatorio = 1, .requisito = ID_F1_PISTA,
        .objetivo = "investigue o computador C1.",
        .mensagemBloqueio = "O computador C1 esta bloqueado. Encontre a pista (?) primeiro.",
        .titulo = "COMPUTADOR C1 - AFIRMACOES DA IA NEXUS",
        .desafios = {
            { .tipo = DESAFIO_VERDADEIRO_FALSO,
              .contexto = { "Pista: \"O servidor principal foi desligado as 22h.\"", "",
                            "A IA NEXUS afirma:",
                            "  p: \"O servidor principal esta ligado.\"" },
              .pergunta = "Qual o valor logico de p?",
              .gabarito = { .letra = 'F' }, .pontos = 10, .penalidade = 5,
              .explicacaoErro = "A pista diz que o servidor foi DESLIGADO, entao p e Falsa." },
            { .tipo = DESAFIO_VERDADEIRO_FALSO,
              .contexto = { "Voce ja sabe que p e Falsa.", "",
                            "  ~p: \"Nao e verdade que o servidor principal",
                            "       esta ligado.\"" },
              .pergunta = "Qual o valor logico de ~p (negacao de p)?",
              .gabarito = { .letra = 'V' }, .pontos = 10, .penalidade = 5,
              .explicacaoErro = "A negacao inverte o valor: se p = F, entao ~p = V." }
        }
    },
    [ID_F1_C2] = {
        .fase = FASE_VERDADE, .tipo = OBJ_COMPUTADOR, .linha = 5, .coluna = 9,
        .rotulo = "C2", .obrigatorio = 1, .requisito = ID_F1_C1,
        .objetivo = "corrija o filtro de confianca do computador C2.",
        .mensagemBloqueio = "Acesso negado ao C2. Primeiro corrija as afirmacoes do C1.",
        .titulo = "COMPUTADOR C2 - FILTRO DE CONFIANCA",
        .desafios = {
            { .tipo = DESAFIO_VERDADEIRO_FALSO,
              .contexto = { "Resposta CONFIAVEL = p ^ q  (em C: p && q)",
                            "  p = \"a resposta cita uma fonte\"",
                            "  q = \"o dado confere com as pistas\"", "",
                            "Tabela-verdade, linha 1:  p = V  e  q = V" },
              .pergunta = "Quanto vale p ^ q nessa linha?",
              .gabarito = { .letra = 'V' }, .pontos = 5, .penalidade = 3,
              .explicacaoErro = "p ^ q so e V quando p E q sao V ao mesmo tempo." },
            { .tipo = DESAFIO_VERDADEIRO_FALSO,
              .contexto = { "Resposta CONFIAVEL = p ^ q  (em C: p && q)", "",
                            "Tabela-verdade, linha 2:  p = V  e  q = F" },
              .pergunta = "Quanto vale p ^ q nessa linha?",
              .gabarito = { .letra = 'F' }, .pontos = 5, .penalidade = 3,
              .explicacaoErro = "p ^ q so e V quando p E q sao V ao mesmo tempo." },
            { .tipo = DESAFIO_VERDADEIRO_FALSO,
              .contexto = { "Resposta CONFIAVEL = p ^ q  (em C: p && q)", "",
                            "Tabela-verdade, linha 3:  p = F  e  q = V" },
              .pergunta = "Quanto vale p ^ q nessa linha?",
              .gabarito = { .letra = 'F' }, .pontos = 5, .penalidade = 3,
              .explicacaoErro = "p ^ q so e V quando p E q sao V ao mesmo tempo." },
            { .tipo = DESAFIO_VERDADEIRO_FALSO,
              .contexto = { "Resposta CONFIAVEL = p ^ q  (em C: p && q)", "",
                            "Tabela-verdade, linha 4:  p = F  e  q = F" },
              .pergunta = "Quanto vale p ^ q nessa linha?",
              .gabarito = { .letra = 'F' }, .pontos = 5, .penalidade = 3,
              .explicacaoErro = "p ^ q so e V quando p E q sao V ao mesmo tempo." }
        }
    },
    [ID_F1_PORTA] = {
        .fase = FASE_VERDADE, .tipo = OBJ_PORTA, .linha = 3, .coluna = 15,
        .rotulo = "D", .obrigatorio = 0, .requisito = SEM_REQUISITO,
        .mensagemBloqueio = "Porta D trancada: ela so abre se C1 E C2 estiverem corrigidos."
    },
    [ID_F1_CHAVE] = {
        .fase = FASE_VERDADE, .tipo = OBJ_CHAVE, .linha = 2, .coluna = 19,
        .rotulo = "K", .obrigatorio = 0, .requisito = SEM_REQUISITO
    },

    /* ----------------------- MISSAO 2: PRIVACIDADE ----------------------- */
    [ID_F2_A1] = {
        .fase = FASE_PRIVACIDADE, .tipo = OBJ_ARQUIVO, .linha = 1, .coluna = 8,
        .rotulo = "A1", .obrigatorio = 1, .requisito = SEM_REQUISITO,
        .objetivo = "procure o codigo de acesso nos arquivos (A).",
        .titulo = "ARQUIVO A1 - acesso_sistema.txt",
        .itemColetado = "Codigo de acesso: 2048",
        .desafios = {
            { .tipo = DESAFIO_MULTIPLA_ESCOLHA,
              .contexto = { "Conteudo do arquivo:",
                            "  Codigo de acesso: 2048      [NECESSARIO]",
                            "  CPF do funcionario: ***     [DADO PESSOAL]",
                            "  Endereco residencial: ***   [DADO PESSOAL]" },
              .pergunta = "O que voce deve guardar para a missao?",
              .alternativas = { "Apenas o codigo de acesso",
                                "O arquivo inteiro, com os dados pessoais",
                                "Nada: apagar o arquivo sem ler" },
              .gabarito = { .opcao = 1 }, .pontos = 10, .penalidade = 5,
              .explicacaoErro = "Guarde APENAS o dado necessario. CPF e endereco nao servem a missao." }
        }
    },
    [ID_F2_A2] = {
        .fase = FASE_PRIVACIDADE, .tipo = OBJ_ARQUIVO, .linha = 3, .coluna = 12,
        .rotulo = "A2", .obrigatorio = 0, .requisito = SEM_REQUISITO,
        .titulo = "!!! AVISO DE PRIVACIDADE !!!",
        .texto = { "Este arquivo guarda apenas DADOS PESSOAIS (CPF,",
                   "endereco, telefone) que NAO sao necessarios para",
                   "a missao.", "",
                   "Um sistema de IA deve usar apenas os dados de que",
                   "realmente precisa. Coletar dados sem necessidade",
                   "coloca a privacidade das pessoas em risco." }
    },
    [ID_F2_COMPUTADOR] = {
        .fase = FASE_PRIVACIDADE, .tipo = OBJ_COMPUTADOR, .linha = 4, .coluna = 20,
        .rotulo = "C", .obrigatorio = 1, .requisito = ID_F2_A1,
        .objetivo = "use o codigo no computador bloqueado (C).",
        .mensagemBloqueio = "Sistema bloqueado: encontre o codigo de acesso em um arquivo (A).",
        .titulo = "COMPUTADOR C - SISTEMA BLOQUEADO",
        .desafios = {
            { .tipo = DESAFIO_CODIGO,
              .contexto = { "Este computador guarda dados pessoais sem",
                            "necessidade. Digite o codigo de acesso para",
                            "desbloquear o sistema e ativar a protecao." },
              .pergunta = "Digite o codigo de acesso (4 digitos):",
              .gabarito = { .codigo = "2048" }, .pontos = 15, .penalidade = 5,
              .explicacaoErro = "Codigo incorreto! Confira o codigo guardado no inventario (I)." }
        }
    },
    [ID_F2_CHAVE] = {
        .fase = FASE_PRIVACIDADE, .tipo = OBJ_CHAVE, .linha = 5, .coluna = 21,
        .rotulo = "K", .obrigatorio = 0, .requisito = SEM_REQUISITO
    },

    /* ------------------------- MISSAO 3: JUSTICA ------------------------- */
    [ID_F3_PISTA] = {
        .fase = FASE_JUSTICA, .tipo = OBJ_PISTA, .linha = 1, .coluna = 8,
        .rotulo = "?", .obrigatorio = 1, .requisito = SEM_REQUISITO,
        .objetivo = "encontre a pista (?).",
        .titulo = "PISTA ENCONTRADA!",
        .texto = { "Uma mensagem no chao diz:", "",
                   "  \"O sistema esta utilizando uma informacao",
                   "   inadequada para tomar uma decisao.\"", "",
                   "Quando uma IA usa dados que nao deveriam influenciar",
                   "uma decisao, ela pode ser INJUSTA. Isso e VIES." }
    },
    [ID_F3_RESULTADOS] = {
        .fase = FASE_JUSTICA, .tipo = OBJ_COMPUTADOR, .linha = 4, .coluna = 14,
        .rotulo = "C2", .obrigatorio = 1, .requisito = ID_F3_PISTA,
        .objetivo = "veja os resultados no computador C2.",
        .mensagemBloqueio = "O computador C2 esta bloqueado. Encontre a pista (?) primeiro.",
        .titulo = "COMPUTADOR C2 - RESULTADOS DA IA",
        .texto = { "Pedidos de bolsa de estudo:", "",
                   "  Ana   - nota 9.0 - freq. 95% - bairro X  RECUSADA",
                   "  Bruno - nota 6.0 - freq. 80% - bairro Y  APROVADO", "",
                   "Por que a aluna com a maior nota foi recusada?",
                   "Veja os criterios no computador C1." }
    },
    [ID_F3_DECISAO] = {
        .fase = FASE_JUSTICA, .tipo = OBJ_COMPUTADOR, .linha = 3, .coluna = 6,
        .rotulo = "C1", .obrigatorio = 1, .requisito = ID_F3_RESULTADOS,
        .objetivo = "corrija o sistema de decisao no computador C1.",
        .mensagemBloqueio = "Primeiro veja os resultados da IA no computador C2.",
        .titulo = "COMPUTADOR C1 - SISTEMA DE DECISAO",
        .desafios = {
            { .tipo = DESAFIO_MULTIPLA_ESCOLHA,
              .contexto = { "Criterios usados pela IA para aprovar a bolsa:" },
              .pergunta = "Qual criterio e INADEQUADO e deve ser removido?",
              .alternativas = { "Nota do aluno",
                                "Frequencia nas aulas",
                                "Bairro onde o aluno mora" },
              .gabarito = { .opcao = 3 }, .pontos = 15, .penalidade = 5,
              .explicacaoErro = "Esse criterio e justo. Procure o que NAO deveria influenciar a bolsa." },
            { .tipo = DESAFIO_MULTIPLA_ESCOLHA,
              .contexto = { "O criterio \"bairro\" foi removido.", "",
                            "  Ana   - nota 9.0 - frequencia 95%",
                            "  Bruno - nota 6.0 - frequencia 80%" },
              .pergunta = "Com criterios justos, quem recebe a bolsa?",
              .alternativas = { "Ana", "Bruno", "Ninguem" },
              .gabarito = { .opcao = 1 }, .pontos = 10, .penalidade = 5,
              .explicacaoErro = "Sem o vies, vale o merito: Ana tem nota e frequencia maiores." }
        }
    },
    [ID_F3_CHAVE] = {
        .fase = FASE_JUSTICA, .tipo = OBJ_CHAVE, .linha = 5, .coluna = 20,
        .rotulo = "K", .obrigatorio = 0, .requisito = SEM_REQUISITO
    },

    /* ---------------------------- FASE FINAL ----------------------------- */
    [ID_PORTA_FINAL] = {
        .fase = FASE_SAIDA, .tipo = OBJ_PORTA_FINAL, .linha = 3, .coluna = 23,
        .rotulo = "D", .obrigatorio = 0, .requisito = SEM_REQUISITO,
        .objetivo = "va ate a porta D e abra a saida."
    }
};

/*
 * ESTADO GLOBAL DA PARTIDA
 * Todas as funcoes do jogo leem e alteram esta mesma variavel. Assim o
 * estado da partida e compartilhado entre as funcoes sem passar enderecos
 * de memoria (ponteiros), que ficam fora do escopo desta unidade.
 */
JogoEstado estado;

/* ============================================================================
 * 4. PROTOTIPOS
 * ========================================================================== */

/* Terminal e leitura de teclas */
void prepararTerminal(void);
void limparTela(void);
int  lerTeclaBruta(void);
char lerTeclaValida(const char teclasAceitas[]);
int  contemTecla(const char teclasAceitas[], char tecla);
void exibirTeclasAceitas(const char teclasAceitas[]);
void descartarRestoDaLinha(void);

/* Strings e textos (string.h com controle de limites) */
void copiarTextoSeguro(char destino[], const char origem[], int tamanho);
void converterParaMaiusculas(char texto[]);
int  textoTerminado(const char texto[], int tamanho);
int  contarLinhasUsadas(const char linhas[][TAM_LINHA], int maximo);
void exibirLinhas(const char linhas[][TAM_LINHA], int maximo);

/* Validacao e consulta dos dados das missoes */
int  validarDadosDoJogo(void);
int  validarDesafio(int idObjeto, int indiceDesafio);
int  contarDesafios(int idObjeto);
int  contarAlternativas(int idObjeto, int indiceDesafio);

/* Estado da partida e jogador */
void reiniciarPartida(void);
void lerNomeJogador(void);
void definirMensagem(TomMensagem tom, const char texto[]);

/* Regras do mapa e dos objetos */
int  objetoResolvido(int id);
int  missaoConcluida(FaseJogo fase);
int  objetoVisivel(int id);
int  portaAberta(int id);
int  objetoNaCelula(int linha, int coluna);
int  celulaLivre(int linha, int coluna);
int  buscarObjetoProximo(void);
void copiarObjetivo(char destino[], int tamanho);
void copiarTituloFase(FaseJogo fase, char destino[], int tamanho);

/* Acoes do jogador */
void moverJogador(char tecla);
void interagir(void);
void coletarChave(int id);
void avancarFase(void);

/* Desafios: correcao e pontuacao */
int  indiceDesafioAtual(void);
void processarResposta(char tecla);
ResultadoResposta corrigirResposta(int idObjeto, int indiceDesafio, char tecla);
void registrarResultado(int idObjeto, int indiceDesafio, int correta);
int  contarChaves(const int chaves[], int quantidade);
int  calcularPontuacaoFinal(void);
int  calcularPontuacaoMaxima(void);
void classificarDesempenho(int pontuacao, int maxima, char buffer[], int tamanho);

/* Telas */
void desenharTela(void);
void exibirCabecalhoFase(void);
void exibirMenu(void);
void exibirInstrucoes(void);
void exibirMapa(void);
void exibirObjetoNoMapa(int id, int posicaoRotulo);
void exibirInfo(void);
void exibirDesafio(void);
void exibirInventario(void);
void exibirChaveObtida(void);
void exibirPortaFinal(void);
void exibirVitoria(void);
void exibirConfirmacaoSaida(void);
void exibirRodape(void);
void montarTeclasAceitas(char teclas[], int tamanho);

/* Processamento das teclas por tela */
void processarTecla(char tecla);
void processarMenuPrincipal(char tecla);
void processarMapa(char tecla);
void processarVitoria(char tecla);
void processarConfirmacaoSaida(char tecla);

/* ============================================================================
 * 5. MAIN: GAME LOOP
 * A cada volta: desenha a tela, mostra o rodape, le uma tecla VALIDA e
 * processa a tecla. Repete ate o jogador escolher sair.
 * ========================================================================== */
int main(void) {
    char teclasAceitas[TAM_TECLAS];
    char tecla;

    prepararTerminal();

    /* Confere os dados das missoes antes de comecar (protege contra erros de
     * digitacao nos vetores de dados). */
    if (!validarDadosDoJogo()) {
        printf("\n  Os dados das missoes estao inconsistentes. Corrija-os e compile de novo.\n");
        return 1;
    }

    copiarTextoSeguro(estado.jogador.nome, "Jogador", TAM_NOME + 1);
    estado.tela = TELA_MENU;
    estado.objetoAtual = NENHUM_OBJETO;

    while (estado.tela != TELA_ENCERRAR) {
        limparTela();
        desenharTela();
        exibirRodape();

        montarTeclasAceitas(teclasAceitas, TAM_TECLAS);
        exibirTeclasAceitas(teclasAceitas);
        tecla = lerTeclaValida(teclasAceitas);
        processarTecla(tecla);
    }

    printf("\n  Obrigado por jogar NEXUS! Ate a proxima.\n\n");
    return 0;
}

/* ============================================================================
 * 6. IMPLEMENTACAO DAS FUNCOES
 * ========================================================================== */

/* ---------------------------------------------------------------------------
 * 6.1 TERMINAL E LEITURA DE TECLAS
 * ------------------------------------------------------------------------- */

/* Ativa UTF-8 (molduras e simbolos) e as cores ANSI no terminal do Windows. */
void prepararTerminal(void) {
    system("chcp 65001 > nul");
    system("");
}

/* Limpa a tela antes de desenhar a proxima. */
void limparTela(void) {
    system("cls");
}

/* Le UMA tecla sem esperar ENTER. Setas e teclas especiais viram
 * TECLA_IGNORADA. */
int lerTeclaBruta(void) {
    int tecla = _getch();
    if (tecla == TECLA_ESPECIAL_1 || tecla == TECLA_ESPECIAL_2) {
        _getch();                        /* descarta o segundo codigo */
        return TECLA_IGNORADA;
    }
    return tecla;
}

/* Le teclas ate receber uma que esteja em teclasAceitas (string vazia =
 * qualquer tecla). Nunca trava nem encerra com tecla errada: apenas avisa. */
char lerTeclaValida(const char teclasAceitas[]) {
    int lida;
    char tecla;
    int avisos = 0;

    while (1) {
        lida = lerTeclaBruta();

        if (lida == TECLA_IGNORADA || lida == '\n' || lida == '\r' || lida == '\t') {
            continue;                    /* espaco, ENTER e setas: ignorados */
        }
        if (lida < 33 || lida > 126) {   /* acentos e teclas de controle     */
            avisos++;
            printf("  " COR_ERRO "Tecla especial nao aceita." COR_RESET
                   " Tente novamente. (avisos: %d)\n", avisos);
            continue;
        }

        tecla = (char) lida;
        if (tecla >= 'a' && tecla <= 'z') {
            tecla = (char) (tecla - ('a' - 'A'));   /* 'w' -> 'W' */
        }

        if (strlen(teclasAceitas) == 0 || contemTecla(teclasAceitas, tecla)) {
            return tecla;
        }

        avisos++;
        printf("  " COR_ERRO "Tecla '%c' invalida!" COR_RESET
               " Tente novamente. (avisos: %d)\n", tecla, avisos);
    }
}

/* 1 se a tecla aparece na string de teclas aceitas. */
int contemTecla(const char teclasAceitas[], char tecla) {
    int i;
    int total = (int) strlen(teclasAceitas);
    for (i = 0; i < total; i++) {
        if (teclasAceitas[i] == tecla) {
            return 1;
        }
    }
    return 0;
}

/* Mostra "Teclas aceitas: W, A, S..." a partir da string de teclas. */
void exibirTeclasAceitas(const char teclasAceitas[]) {
    int i;
    int total = (int) strlen(teclasAceitas);

    printf("\n  " COR_DIM "Teclas aceitas: ");
    if (total == 0) {
        printf("qualquer tecla");
    }
    for (i = 0; i < total; i++) {
        printf("%c%s", teclasAceitas[i], (i < total - 1) ? ", " : "");
    }
    printf(COR_RESET "\n");
}

/* Joga fora o que sobrou de uma linha digitada longa demais. */
void descartarRestoDaLinha(void) {
    int caractere;
    do {
        caractere = getchar();
    } while (caractere != '\n' && caractere != EOF);
}

/* ---------------------------------------------------------------------------
 * 6.2 STRINGS E TEXTOS
 * ------------------------------------------------------------------------- */

/* Copia origem para destino sem ultrapassar 'tamanho' e sempre com '\0'.
 * Mede a origem com strlen, limita a copia a tamanho - 1 caracteres e
 * termina a string manualmente. */
void copiarTextoSeguro(char destino[], const char origem[], int tamanho) {
    int i;
    int quantidade;

    if (tamanho <= 0) {
        return;
    }
    quantidade = (int) strlen(origem);
    if (quantidade > tamanho - 1) {
        quantidade = tamanho - 1;                /* corta o que nao cabe */
    }
    for (i = 0; i < quantidade; i++) {
        destino[i] = origem[i];
    }
    destino[quantidade] = '\0';
}

/* Converte o texto para maiusculas (usado para comparar nomes). */
void converterParaMaiusculas(char texto[]) {
    int i;
    int total = (int) strlen(texto);
    for (i = 0; i < total; i++) {
        if (texto[i] >= 'a' && texto[i] <= 'z') {
            texto[i] = (char) (texto[i] - ('a' - 'A'));
        }
    }
}

/* 1 se o vetor de char tem '\0' dentro do seu tamanho (string valida). */
int textoTerminado(const char texto[], int tamanho) {
    int i;
    for (i = 0; i < tamanho; i++) {
        if (texto[i] == '\0') {
            return 1;
        }
    }
    return 0;
}

/* Quantas linhas de um bloco de texto sao usadas (ate a ultima nao vazia). */
int contarLinhasUsadas(const char linhas[][TAM_LINHA], int maximo) {
    int i;
    int usadas = 0;
    for (i = 0; i < maximo; i++) {
        if (strlen(linhas[i]) > 0) {
            usadas = i + 1;
        }
    }
    return usadas;
}

/* Exibe as linhas usadas de um bloco de texto (matriz de char). */
void exibirLinhas(const char linhas[][TAM_LINHA], int maximo) {
    int i;
    int usadas = contarLinhasUsadas(linhas, maximo);
    for (i = 0; i < usadas; i++) {
        printf("  %s\n", linhas[i]);
    }
}

/* ---------------------------------------------------------------------------
 * 6.3 VALIDACAO E CONSULTA DOS DADOS DAS MISSOES
 * ------------------------------------------------------------------------- */

/* Confere mapas, objetos e desafios. Retorna 1 se tudo estiver correto. */
int validarDadosDoJogo(void) {
    int fase, linha, id, i;

    for (fase = 0; fase < TOTAL_FASES; fase++) {
        for (linha = 0; linha < ALTURA_MAPA; linha++) {
            if ((int) strlen(MAPAS[fase][linha]) != LARGURA_MAPA) {
                printf("  ERRO: mapa da fase %d, linha %d, com largura errada.\n", fase, linha);
                return 0;
            }
        }
    }

    for (id = 0; id < TOTAL_OBJETOS; id++) {
        if (!textoTerminado(OBJETOS[id].rotulo, TAM_ROTULO) || strlen(OBJETOS[id].rotulo) == 0 ||
            !textoTerminado(OBJETOS[id].objetivo, TAM_LINHA) ||
            !textoTerminado(OBJETOS[id].mensagemBloqueio, TAM_EXPLICACAO) ||
            !textoTerminado(OBJETOS[id].titulo, TAM_TITULO) ||
            !textoTerminado(OBJETOS[id].itemColetado, TAM_LINHA)) {
            printf("  ERRO: texto longo demais no objeto %d.\n", id);
            return 0;
        }
        for (i = 0; i < MAX_LINHAS_TEXTO; i++) {
            if (!textoTerminado(OBJETOS[id].texto[i], TAM_LINHA)) {
                printf("  ERRO: linha de texto longa demais no objeto %d.\n", id);
                return 0;
            }
        }
        if (OBJETOS[id].linha < 0 || OBJETOS[id].linha >= ALTURA_MAPA || OBJETOS[id].coluna < 0 ||
            OBJETOS[id].coluna + (int) strlen(OBJETOS[id].rotulo) > LARGURA_MAPA) {
            printf("  ERRO: objeto %d fora do mapa.\n", id);
            return 0;
        }
        if (OBJETOS[id].requisito != SEM_REQUISITO &&
            (OBJETOS[id].requisito < 0 || OBJETOS[id].requisito >= TOTAL_OBJETOS)) {
            printf("  ERRO: requisito invalido no objeto %d.\n", id);
            return 0;
        }
        for (i = 0; i < contarDesafios(id); i++) {
            if (!validarDesafio(id, i)) {
                return 0;
            }
        }
    }

    for (i = 0; i < TOTAL_MISSOES; i++) {
        if (!textoTerminado(MISSOES[i].titulo, TAM_TITULO) ||
            !textoTerminado(MISSOES[i].nomeChave, TAM_TITULO) ||
            !textoTerminado(MISSOES[i].tema, TAM_LINHA)) {
            printf("  ERRO: texto longo demais na missao %d.\n", i + 1);
            return 0;
        }
        for (linha = 0; linha < MAX_LINHAS_TEXTO; linha++) {
            if (!textoTerminado(MISSOES[i].licao[linha], TAM_LINHA)) {
                printf("  ERRO: licao longa demais na missao %d.\n", i + 1);
                return 0;
            }
        }
    }
    return 1;
}

/* Confere textos e gabarito de um desafio, conforme o seu tipo. */
int validarDesafio(int idObjeto, int indiceDesafio) {
    Desafio desafio = OBJETOS[idObjeto].desafios[indiceDesafio];   /* copia */
    int i;
    int valido = 1;

    for (i = 0; i < MAX_LINHAS_TEXTO; i++) {
        valido = valido && textoTerminado(desafio.contexto[i], TAM_LINHA);
    }
    for (i = 0; i < MAX_ALTERNATIVAS; i++) {
        valido = valido && textoTerminado(desafio.alternativas[i], TAM_ALTERNATIVA);
    }
    valido = valido && textoTerminado(desafio.explicacaoErro, TAM_EXPLICACAO);
    if (!valido) {
        printf("  ERRO: texto longo demais em um desafio do objeto %d.\n", idObjeto);
        return 0;
    }

    switch (desafio.tipo) {
        case DESAFIO_VERDADEIRO_FALSO:
            valido = (desafio.gabarito.letra == 'V' || desafio.gabarito.letra == 'F');
            break;
        case DESAFIO_MULTIPLA_ESCOLHA:
            valido = (desafio.gabarito.opcao >= 1 &&
                      desafio.gabarito.opcao <= contarAlternativas(idObjeto, indiceDesafio));
            break;
        case DESAFIO_CODIGO:
            valido = textoTerminado(desafio.gabarito.codigo, TAM_CODIGO) &&
                     strlen(desafio.gabarito.codigo) > 0 &&
                     strspn(desafio.gabarito.codigo, "0123456789") ==
                         strlen(desafio.gabarito.codigo);
            break;
        default:
            valido = 0;
            break;
    }
    if (!valido) {
        printf("  ERRO: gabarito invalido em um desafio do objeto %d.\n", idObjeto);
    }
    return valido;
}

/* Quantos desafios o objeto tem (para no primeiro sem pergunta). */
int contarDesafios(int idObjeto) {
    int total = 0;
    while (total < MAX_DESAFIOS_OBJETO && strlen(OBJETOS[idObjeto].desafios[total].pergunta) > 0) {
        total++;
    }
    return total;
}

/* Quantas alternativas o desafio tem (para na primeira vazia). */
int contarAlternativas(int idObjeto, int indiceDesafio) {
    int total = 0;
    while (total < MAX_ALTERNATIVAS &&
           strlen(OBJETOS[idObjeto].desafios[indiceDesafio].alternativas[total]) > 0) {
        total++;
    }
    return total;
}

/* ---------------------------------------------------------------------------
 * 6.4 ESTADO DA PARTIDA E JOGADOR
 * ------------------------------------------------------------------------- */

/* Zera o progresso para uma nova partida (o nome do jogador e mantido).
 * Usada por "Iniciar jogo" e por "Jogar novamente" (sem repetir codigo). */
void reiniciarPartida(void) {
    char texto[TAM_MENSAGEM];

    estado.fase = FASE_VERDADE;
    estado.jogadorLinha = INICIO_LINHA;
    estado.jogadorColuna = INICIO_COLUNA;
    estado.objetoAtual = NENHUM_OBJETO;
    memset(estado.visitado, 0, sizeof(estado.visitado));
    memset(estado.progresso, 0, sizeof(estado.progresso));
    estado.codigoDigitado[0] = '\0';

    estado.jogador.pontosAcertos = 0;
    estado.jogador.pontosPenalidade = 0;
    estado.jogador.bonusChaves = 0;
    estado.jogador.acertos = 0;
    estado.jogador.erros = 0;
    memset(estado.jogador.chaves, 0, sizeof(estado.jogador.chaves));

    snprintf(texto, sizeof(texto), "Bem-vindo(a), %s! Reuna as %d chaves para escapar.",
             estado.jogador.nome, TOTAL_MISSOES);
    definirMensagem(TOM_NEUTRO, texto);
}

/* Le o nome do jogador com fgets, validando tamanho e conteudo. */
void lerNomeJogador(void) {
    char entrada[TAM_ENTRADA];
    char maiusculas[TAM_ENTRADA];
    int tamanho;

    limparTela();
    printf(CAIXA_TOPO);
    printf(CAIXA_ESQ COR_TITULO "  %-48s" COR_RESET CAIXA_DIR, "IDENTIFICACAO DO JOGADOR");
    printf(CAIXA_BASE);
    printf("  Digite seu nome (1 a %d caracteres) e aperte ENTER.\n\n", TAM_NOME);

    while (1) {
        printf("  > ");

        if (fgets(entrada, TAM_ENTRADA, stdin) == NULL) {
            copiarTextoSeguro(estado.jogador.nome, "Jogador", TAM_NOME + 1);
            return;                               /* entrada encerrada */
        }

        tamanho = (int) strlen(entrada);
        if (strcspn(entrada, "\n") == strlen(entrada) && tamanho == TAM_ENTRADA - 1) {
            descartarRestoDaLinha();              /* sobrou texto: longo demais */
            printf("  " COR_ERRO "Nome longo demais (maximo %d caracteres)." COR_RESET "\n", TAM_NOME);
            continue;
        }

        entrada[strcspn(entrada, "\r\n")] = '\0';   /* remove o ENTER */
        tamanho = (int) strlen(entrada);

        if (tamanho == 0 || strspn(entrada, " ") == strlen(entrada)) {
            printf("  " COR_ERRO "O nome nao pode ficar vazio." COR_RESET "\n");
        } else if (tamanho > TAM_NOME) {
            printf("  " COR_ERRO "Nome longo demais (maximo %d caracteres)." COR_RESET "\n", TAM_NOME);
        } else {
            copiarTextoSeguro(maiusculas, entrada, TAM_ENTRADA);
            converterParaMaiusculas(maiusculas);
            if (strcmp(maiusculas, "NEXUS") == 0) {
                printf("  " COR_AVISO "Esse nome pertence a IA! Escolha outro." COR_RESET "\n");
            } else {
                copiarTextoSeguro(estado.jogador.nome, entrada, TAM_NOME + 1);
                return;
            }
        }
    }
}

/* Guarda a mensagem do rodape (exibida uma unica vez). */
void definirMensagem(TomMensagem tom, const char texto[]) {
    estado.tomMensagem = tom;
    copiarTextoSeguro(estado.mensagem, texto, TAM_MENSAGEM);
}

/* ---------------------------------------------------------------------------
 * 6.5 REGRAS DO MAPA E DOS OBJETOS
 * ------------------------------------------------------------------------- */

/* Objeto de leitura: resolvido quando visto. Objeto com desafios: resolvido
 * quando todos os desafios forem acertados. */
int objetoResolvido(int id) {
    int total = contarDesafios(id);
    return (total == 0) ? estado.visitado[id] : (estado.progresso[id] >= total);
}

/* Missao concluida = todos os objetos obrigatorios da fase resolvidos. */
int missaoConcluida(FaseJogo fase) {
    int id;
    for (id = 0; id < TOTAL_OBJETOS; id++) {
        if (OBJETOS[id].fase == fase && OBJETOS[id].obrigatorio && !objetoResolvido(id)) {
            return 0;
        }
    }
    return 1;
}

/* Define se o objeto aparece no mapa agora. */
int objetoVisivel(int id) {
    if (OBJETOS[id].fase != estado.fase) {
        return 0;
    }
    switch (OBJETOS[id].tipo) {
        case OBJ_PISTA:
            return !estado.visitado[id];              /* some depois de lida */
        case OBJ_CHAVE:
            return missaoConcluida(OBJETOS[id].fase) && !estado.jogador.chaves[OBJETOS[id].fase];
        default:
            return 1;
    }
}

/* Porta interna abre quando a missao da fase e concluida. */
int portaAberta(int id) {
    return OBJETOS[id].tipo == OBJ_PORTA && missaoConcluida(OBJETOS[id].fase);
}

/* Retorna o objeto visivel na celula (ou NENHUM_OBJETO). */
int objetoNaCelula(int linha, int coluna) {
    int id, largura;
    for (id = 0; id < TOTAL_OBJETOS; id++) {
        if (!objetoVisivel(id)) {
            continue;
        }
        largura = (int) strlen(OBJETOS[id].rotulo);
        if (linha == OBJETOS[id].linha && coluna >= OBJETOS[id].coluna &&
            coluna < OBJETOS[id].coluna + largura) {
            return id;
        }
    }
    return NENHUM_OBJETO;
}

/* 1 se o jogador pode pisar na celula (colisao com paredes e objetos). */
int celulaLivre(int linha, int coluna) {
    int id;

    if (linha < 0 || linha >= ALTURA_MAPA || coluna < 0 || coluna >= LARGURA_MAPA) {
        return 0;
    }
    id = objetoNaCelula(linha, coluna);
    if (id != NENHUM_OBJETO) {
        return portaAberta(id);                   /* so a porta aberta passa */
    }
    return MAPAS[estado.fase][linha][coluna] != PAREDE;
}

/* Procura um objeto ativo ao redor do jogador (inclui diagonais).
 * 1a passada: so objetos pendentes (ex.: a chave ao lado de um computador
 * ja corrigido). 2a passada: qualquer objeto proximo. */
int buscarObjetoProximo(void) {
    int id, largura, passada, pendente;

    for (passada = 0; passada < 2; passada++) {
        for (id = 0; id < TOTAL_OBJETOS; id++) {
            if (!objetoVisivel(id) || portaAberta(id)) {
                continue;
            }
            pendente = (OBJETOS[id].tipo == OBJ_CHAVE || OBJETOS[id].tipo == OBJ_PORTA_FINAL ||
                        !objetoResolvido(id));
            if (passada == 0 && !pendente) {
                continue;
            }
            largura = (int) strlen(OBJETOS[id].rotulo);
            if (estado.jogadorLinha >= OBJETOS[id].linha - 1 &&
                estado.jogadorLinha <= OBJETOS[id].linha + 1 &&
                estado.jogadorColuna >= OBJETOS[id].coluna - 1 &&
                estado.jogadorColuna <= OBJETOS[id].coluna + largura) {
                return id;
            }
        }
    }
    return NENHUM_OBJETO;
}

/* Copia o objetivo atual: o primeiro objeto obrigatorio nao resolvido. */
void copiarObjetivo(char destino[], int tamanho) {
    int id;

    if (estado.fase == FASE_SAIDA) {
        copiarTextoSeguro(destino, OBJETOS[ID_PORTA_FINAL].objetivo, tamanho);
        return;
    }
    for (id = 0; id < TOTAL_OBJETOS; id++) {
        if (OBJETOS[id].fase == estado.fase && OBJETOS[id].obrigatorio && !objetoResolvido(id)) {
            copiarTextoSeguro(destino, OBJETOS[id].objetivo, tamanho);
            return;
        }
    }
    copiarTextoSeguro(destino, "missao concluida! Pegue a chave K.", tamanho);
}

/* Copia o titulo da fase para o cabecalho. */
void copiarTituloFase(FaseJogo fase, char destino[], int tamanho) {
    if (fase < TOTAL_MISSOES) {
        copiarTextoSeguro(destino, MISSOES[fase].titulo, tamanho);
    } else {
        copiarTextoSeguro(destino, TITULO_FASE_FINAL, tamanho);
    }
}

/* ---------------------------------------------------------------------------
 * 6.6 ACOES DO JOGADOR
 * ------------------------------------------------------------------------- */

/* Move uma casa em W/A/S/D, se o destino estiver livre. */
void moverJogador(char tecla) {
    int destinoLinha = estado.jogadorLinha;
    int destinoColuna = estado.jogadorColuna;

    switch (tecla) {
        case 'W': destinoLinha--;  break;
        case 'S': destinoLinha++;  break;
        case 'A': destinoColuna--; break;
        case 'D': destinoColuna++; break;
        default:  return;
    }

    if (celulaLivre(destinoLinha, destinoColuna)) {
        estado.jogadorLinha = destinoLinha;
        estado.jogadorColuna = destinoColuna;
    } else {
        definirMensagem(TOM_AVISO, "Caminho bloqueado! Voce nao pode atravessar obstaculos.");
    }
}

/* Tecla E: interage com o objeto proximo, respeitando a ordem da missao. */
void interagir(void) {
    int id = buscarObjetoProximo();

    if (id == NENHUM_OBJETO) {
        definirMensagem(TOM_AVISO, "Nada para interagir aqui. Chegue perto de ?, C, A, D ou K.");
        return;
    }

    if (OBJETOS[id].requisito != SEM_REQUISITO && !objetoResolvido(OBJETOS[id].requisito)) {
        definirMensagem(TOM_AVISO, OBJETOS[id].mensagemBloqueio);
        return;
    }

    switch (OBJETOS[id].tipo) {
        case OBJ_PORTA:
            definirMensagem(TOM_AVISO, OBJETOS[id].mensagemBloqueio);
            break;
        case OBJ_CHAVE:
            coletarChave(id);
            break;
        case OBJ_PORTA_FINAL:
            estado.tela = TELA_PORTA_FINAL;
            break;
        case OBJ_PISTA:
        case OBJ_COMPUTADOR:
        case OBJ_ARQUIVO:
            estado.objetoAtual = id;
            if (contarDesafios(id) == 0) {
                estado.visitado[id] = 1;          /* objeto so de leitura */
                estado.tela = TELA_INFO;
            } else {
                estado.codigoDigitado[0] = '\0';
                estado.tela = TELA_DESAFIO;
            }
            break;
        default:
            break;
    }
}

/* Recolhe a chave da missao e soma o bonus. */
void coletarChave(int id) {
    FaseJogo fase = OBJETOS[id].fase;
    estado.jogador.chaves[fase] = 1;
    estado.jogador.bonusChaves += MISSOES[fase].bonusChave;
    estado.tela = TELA_CHAVE;
}

/* Vai para a proxima fase, com o jogador na posicao inicial. */
void avancarFase(void) {
    char titulo[TAM_TITULO];
    char texto[TAM_MENSAGEM];

    estado.fase = (FaseJogo) (estado.fase + 1);
    estado.jogadorLinha = INICIO_LINHA;
    estado.jogadorColuna = INICIO_COLUNA;
    estado.objetoAtual = NENHUM_OBJETO;
    estado.tela = TELA_MAPA;

    copiarTituloFase(estado.fase, titulo, TAM_TITULO);
    snprintf(texto, sizeof(texto), "Nova area: %s", titulo);
    definirMensagem(TOM_NEUTRO, texto);
}

/* ---------------------------------------------------------------------------
 * 6.7 DESAFIOS: CORRECAO E PONTUACAO
 * ------------------------------------------------------------------------- */

/* Indice do desafio em andamento no objeto aberto (-1 se ja foi resolvido). */
int indiceDesafioAtual(void) {
    int etapa;

    if (estado.objetoAtual == NENHUM_OBJETO) {
        return -1;
    }
    etapa = estado.progresso[estado.objetoAtual];
    return (etapa < contarDesafios(estado.objetoAtual)) ? etapa : -1;
}

/* Trata a tecla na tela de desafio. */
void processarResposta(char tecla) {
    int indice = indiceDesafioAtual();
    ResultadoResposta resultado;

    if (indice == -1 || tecla == 'Q') {           /* resolvido ou saiu */
        estado.codigoDigitado[0] = '\0';
        estado.objetoAtual = NENHUM_OBJETO;
        estado.tela = TELA_MAPA;
        return;
    }

    resultado = corrigirResposta(estado.objetoAtual, indice, tecla);
    if (resultado != RESPOSTA_INCOMPLETA) {
        registrarResultado(estado.objetoAtual, indice, resultado == RESPOSTA_CERTA);
    }
}

/* Compara a tecla com o gabarito (union), conforme o tipo do desafio.
 * No codigo, junta os digitos e so corrige quando o codigo estiver completo. */
ResultadoResposta corrigirResposta(int idObjeto, int indiceDesafio, char tecla) {
    Desafio desafio = OBJETOS[idObjeto].desafios[indiceDesafio];   /* copia */
    char digito[2];
    int correta;

    switch (desafio.tipo) {
        case DESAFIO_VERDADEIRO_FALSO:
            return (tecla == desafio.gabarito.letra) ? RESPOSTA_CERTA : RESPOSTA_ERRADA;

        case DESAFIO_MULTIPLA_ESCOLHA:
            return ((tecla - '0') == desafio.gabarito.opcao) ? RESPOSTA_CERTA : RESPOSTA_ERRADA;

        case DESAFIO_CODIGO:
            digito[0] = tecla;
            digito[1] = '\0';
            strncat(estado.codigoDigitado, digito,
                    (size_t) (TAM_CODIGO - 1) - strlen(estado.codigoDigitado));
            if (strlen(estado.codigoDigitado) < strlen(desafio.gabarito.codigo)) {
                return RESPOSTA_INCOMPLETA;        /* ainda faltam digitos */
            }
            correta = strcmp(estado.codigoDigitado, desafio.gabarito.codigo) == 0;
            estado.codigoDigitado[0] = '\0';
            return correta ? RESPOSTA_CERTA : RESPOSTA_ERRADA;

        default:
            return RESPOSTA_ERRADA;
    }
}

/* Atualiza acertos, erros e pontos; avisa quando a missao termina. */
void registrarResultado(int idObjeto, int indiceDesafio, int correta) {
    char texto[TAM_MENSAGEM];
    int pontos = OBJETOS[idObjeto].desafios[indiceDesafio].pontos;
    int penalidade = OBJETOS[idObjeto].desafios[indiceDesafio].penalidade;

    if (correta) {
        estado.jogador.acertos++;
        estado.jogador.pontosAcertos += pontos;
        estado.progresso[idObjeto]++;

        if (missaoConcluida(estado.fase)) {
            snprintf(texto, sizeof(texto),
                     "Correto! +%d pontos. MISSAO CONCLUIDA: a chave K apareceu no mapa!", pontos);
        } else {
            snprintf(texto, sizeof(texto), "Correto! +%d pontos.", pontos);
        }
        definirMensagem(TOM_SUCESSO, texto);
    } else {
        estado.jogador.erros++;
        estado.jogador.pontosPenalidade += penalidade;
        snprintf(texto, sizeof(texto), "Incorreto (-%d pontos). %s",
                 penalidade, OBJETOS[idObjeto].desafios[indiceDesafio].explicacaoErro);
        definirMensagem(TOM_ERRO, texto);
    }
}

/* Conta as chaves obtidas de forma RECURSIVA:
 * total(n) = chave[n-1] + total(n-1), com total(0) = 0. */
int contarChaves(const int chaves[], int quantidade) {
    return (quantidade <= 0) ? 0 : chaves[quantidade - 1] + contarChaves(chaves, quantidade - 1);
}

/* Pontuacao = acertos - penalidades + bonus das chaves (nunca negativa). */
int calcularPontuacaoFinal(void) {
    int total = estado.jogador.pontosAcertos - estado.jogador.pontosPenalidade +
                estado.jogador.bonusChaves;
    return (total > 0) ? total : 0;
}

/* Maior pontuacao possivel: todos os desafios sem erro + todas as chaves. */
int calcularPontuacaoMaxima(void) {
    int id, i, maxima = 0;
    for (id = 0; id < TOTAL_OBJETOS; id++) {
        for (i = 0; i < contarDesafios(id); i++) {
            maxima += OBJETOS[id].desafios[i].pontos;
        }
    }
    for (i = 0; i < TOTAL_MISSOES; i++) {
        maxima += MISSOES[i].bonusChave;
    }
    return maxima;
}

/* Escreve no buffer a avaliacao do desempenho (percentual da maxima). */
void classificarDesempenho(int pontuacao, int maxima, char buffer[], int tamanho) {
    int percentual = (maxima > 0) ? (pontuacao * 100) / maxima : 0;

    if (percentual >= 90) {
        copiarTextoSeguro(buffer, "EXCELENTE - voce dominou o NEXUS!", tamanho);
    } else if (percentual >= 70) {
        copiarTextoSeguro(buffer, "MUITO BOM - poucos deslizes.", tamanho);
    } else if (percentual >= 50) {
        copiarTextoSeguro(buffer, "BOM - revise as licoes das missoes.", tamanho);
    } else {
        copiarTextoSeguro(buffer, "CONTINUE PRATICANDO!", tamanho);
    }
}

/* ---------------------------------------------------------------------------
 * 6.8 TELAS
 * ------------------------------------------------------------------------- */

/* Desenha a tela atual (o cabecalho aparece nas telas de jogo). */
void desenharTela(void) {
    switch (estado.tela) {
        case TELA_MENU:            exibirMenu();             break;
        case TELA_INSTRUCOES:      exibirInstrucoes();       break;
        case TELA_VITORIA:         exibirVitoria();          break;
        case TELA_CONFIRMAR_SAIDA: exibirConfirmacaoSaida(); break;
        case TELA_MAPA:
            exibirCabecalhoFase();
            exibirMapa();
            break;
        case TELA_INFO:
            exibirCabecalhoFase();
            exibirInfo();
            break;
        case TELA_DESAFIO:
            exibirCabecalhoFase();
            exibirDesafio();
            break;
        case TELA_INVENTARIO:
            exibirCabecalhoFase();
            exibirInventario();
            break;
        case TELA_CHAVE:
            exibirCabecalhoFase();
            exibirChaveObtida();
            break;
        case TELA_PORTA_FINAL:
            exibirCabecalhoFase();
            exibirPortaFinal();
            break;
        default:
            break;
    }
}

/* Moldura com fase, jogador, pontos e chaves. */
void exibirCabecalhoFase(void) {
    char titulo[TAM_TITULO];
    char linha[TAM_MENSAGEM];

    copiarTituloFase(estado.fase, titulo, TAM_TITULO);
    snprintf(linha, sizeof(linha), "%s | Pontos: %d | Chaves: %d/%d",
             estado.jogador.nome, calcularPontuacaoFinal(),
             contarChaves(estado.jogador.chaves, TOTAL_MISSOES), TOTAL_MISSOES);

    printf(CAIXA_TOPO);
    printf(CAIXA_ESQ COR_TITULO "  %-48.48s" COR_RESET CAIXA_DIR, titulo);
    printf(CAIXA_ESQ "  %-48.48s" CAIXA_DIR, linha);
    printf(CAIXA_BASE);
}

/* Menu inicial (US01). */
void exibirMenu(void) {
    printf(CAIXA_TOPO);
    printf(CAIXA_ESQ COR_TITULO "%-50s" COR_RESET CAIXA_DIR, "     _   _  _____ __  __ _   _  ____  ");
    printf(CAIXA_ESQ COR_TITULO "%-50s" COR_RESET CAIXA_DIR, "    | \\ | || ____|\\ \\/ /| | | |/ ___| ");
    printf(CAIXA_ESQ COR_TITULO "%-50s" COR_RESET CAIXA_DIR, "    |  \\| ||  _|   \\  / | | | |\\___ \\ ");
    printf(CAIXA_ESQ COR_TITULO "%-50s" COR_RESET CAIXA_DIR, "    | |\\  || |___  /  \\ | |_| | ___) |");
    printf(CAIXA_ESQ COR_TITULO "%-50s" COR_RESET CAIXA_DIR, "    |_| \\_||_____|/_/\\_\\ \\___/ |____/ ");
    printf(CAIXA_BASE);
    printf("  Voce esta preso em um sistema digital controlado\n");
    printf("  por uma Inteligencia Artificial chamada NEXUS.\n");
    printf("  Conclua as %d missoes, reuna as %d chaves e escape.\n\n", TOTAL_MISSOES, TOTAL_MISSOES);
    printf("    " COR_TECLA "[1]" COR_RESET " INICIAR JOGO\n");
    printf("    " COR_TECLA "[2]" COR_RESET " INSTRUCOES\n");
    printf("    " COR_TECLA "[3]" COR_RESET " SAIR\n");
}

/* Instrucoes (US02). */
void exibirInstrucoes(void) {
    printf(CAIXA_TOPO);
    printf(CAIXA_ESQ COR_TITULO "  %-48s" COR_RESET CAIXA_DIR, "INSTRUCOES");
    printf(CAIXA_BASE);
    printf("  Basta apertar a tecla (nao e preciso apertar ENTER).\n\n");
    printf("    W - Cima            S - Baixo\n");
    printf("    A - Esquerda        D - Direita\n");
    printf("    E - Interagir com um objeto proximo\n");
    printf("    I - Inventario      Q - Sair\n\n");
    printf("  Simbolos do mapa:\n");
    printf("    " COR_JOGADOR SIMBOLO_JOGADOR COR_RESET " jogador   " COR_PAREDE SIMBOLO_PAREDE COR_RESET
           " parede   " COR_PISTA "?" COR_RESET " pista   " COR_COMPUTADOR "C" COR_RESET " computador\n");
    printf("    " COR_ARQUIVO "A" COR_RESET " arquivo   " COR_PORTA "D" COR_RESET " porta   "
           COR_PORTA_ABERTA "/" COR_RESET " porta aberta   " COR_OURO "K" COR_RESET " chave\n\n");
    printf("  Pontuacao: cada acerto soma pontos, cada erro desconta\n");
    printf("  pontos e cada chave da um bonus de 20 pontos.\n\n");
    printf("  Objetivo: conclua as %d missoes, reuna as %d chaves e\n", TOTAL_MISSOES, TOTAL_MISSOES);
    printf("  abra a porta de saida.\n\n");
    printf("  " COR_TECLA "[Qualquer tecla]" COR_RESET " Voltar ao menu\n");
}

/* Mapa da fase (US03 e US04): percorre a MATRIZ e desenha os objetos. */
void exibirMapa(void) {
    char objetivo[TAM_LINHA];
    int linha, coluna, id;

    copiarObjetivo(objetivo, TAM_LINHA);
    printf("  " COR_TITULO "Objetivo: " COR_RESET "%s\n\n", objetivo);

    for (linha = 0; linha < ALTURA_MAPA; linha++) {
        printf("   ");
        for (coluna = 0; coluna < LARGURA_MAPA; coluna++) {
            id = objetoNaCelula(linha, coluna);

            if (linha == estado.jogadorLinha && coluna == estado.jogadorColuna) {
                printf(COR_JOGADOR SIMBOLO_JOGADOR COR_RESET " ");
            } else if (id != NENHUM_OBJETO) {
                exibirObjetoNoMapa(id, coluna - OBJETOS[id].coluna);
            } else if (MAPAS[estado.fase][linha][coluna] == PAREDE) {
                printf(COR_PAREDE SIMBOLO_PAREDE COR_RESET);
            } else {
                printf(COR_DIM SIMBOLO_CHAO COR_RESET);
            }
        }
        printf("\n");
    }

    printf("\n  " COR_JOGADOR SIMBOLO_JOGADOR COR_RESET " voce  " COR_PAREDE SIMBOLO_PAREDE COR_RESET
           " parede  " COR_PISTA "?" COR_RESET " pista  " COR_COMPUTADOR "C" COR_RESET " computador  "
           COR_ARQUIVO "A" COR_RESET " arquivo\n");
    printf("  " COR_PORTA "D" COR_RESET " porta  " COR_PORTA_ABERTA "/" COR_RESET " porta aberta  "
           COR_OURO "K" COR_RESET " chave\n");
    printf(LINHA_FINA);
    printf("  " COR_TECLA "[W A S D]" COR_RESET " mover  " COR_TECLA "[E]" COR_RESET " interagir  "
           COR_TECLA "[I]" COR_RESET " inventario  " COR_TECLA "[Q]" COR_RESET " sair\n");
}

/* Desenha um caractere do rotulo do objeto com a cor do seu tipo. */
void exibirObjetoNoMapa(int id, int posicaoRotulo) {
    char simbolo = OBJETOS[id].rotulo[posicaoRotulo];

    switch (OBJETOS[id].tipo) {
        case OBJ_PISTA:      printf(COR_PISTA);      break;
        case OBJ_COMPUTADOR: printf(COR_COMPUTADOR); break;
        case OBJ_ARQUIVO:    printf(COR_ARQUIVO);    break;
        case OBJ_CHAVE:      printf(COR_OURO);       break;
        case OBJ_PORTA:
            if (portaAberta(id)) {
                printf(COR_PORTA_ABERTA);
                simbolo = '/';
            } else {
                printf(COR_PORTA);
            }
            break;
        case OBJ_PORTA_FINAL:
            printf("%s", (contarChaves(estado.jogador.chaves, TOTAL_MISSOES) == TOTAL_MISSOES)
                             ? COR_PORTA_ABERTA : COR_PORTA);
            break;
        default:
            break;
    }
    printf("%c " COR_RESET, simbolo);
}

/* Tela de leitura: pistas, avisos e resultados. */
void exibirInfo(void) {
    int id = estado.objetoAtual;

    printf("  %s%s" COR_RESET "\n", (OBJETOS[id].tipo == OBJ_PISTA) ? COR_OK : COR_TITULO,
           OBJETOS[id].titulo);
    printf(LINHA_FINA);
    exibirLinhas(OBJETOS[id].texto, MAX_LINHAS_TEXTO);
    printf("\n  " COR_TECLA "[E]" COR_RESET " Continuar\n");
}

/* Tela de desafio: contexto, pergunta e opcoes conforme o tipo. */
void exibirDesafio(void) {
    int id = estado.objetoAtual;
    int indice = indiceDesafioAtual();
    int total = contarDesafios(id);
    int i, digitados;
    Desafio desafio;

    printf("  " COR_TITULO "%s" COR_RESET "\n", OBJETOS[id].titulo);
    printf(LINHA_FINA);

    if (indice == -1) {
        printf("  " COR_OK "SISTEMA CORRIGIDO!" COR_RESET "\n\n");
        printf("  " COR_TECLA "[E]" COR_RESET " Voltar ao mapa\n");
        return;
    }
    desafio = OBJETOS[id].desafios[indice];             /* copia */

    if (total > 1) {
        printf("  " COR_DIM "Etapa %d de %d" COR_RESET "\n\n", indice + 1, total);
    }
    exibirLinhas(OBJETOS[id].desafios[indice].contexto, MAX_LINHAS_TEXTO);
    printf("\n  %s\n", desafio.pergunta);
    printf("  " COR_DIM "(acerto: +%d pontos | erro: -%d pontos)" COR_RESET "\n\n",
           desafio.pontos, desafio.penalidade);

    switch (desafio.tipo) {
        case DESAFIO_VERDADEIRO_FALSO:
            printf("  " COR_TECLA "[V]" COR_RESET " Verdadeiro  " COR_TECLA "[F]" COR_RESET " Falso  "
                   COR_TECLA "[Q]" COR_RESET " Sair do computador\n");
            break;
        case DESAFIO_MULTIPLA_ESCOLHA:
            for (i = 0; i < contarAlternativas(id, indice); i++) {
                printf("    " COR_TECLA "[%d]" COR_RESET " %s\n", i + 1, desafio.alternativas[i]);
            }
            printf("    " COR_TECLA "[Q]" COR_RESET " Sair\n");
            break;
        case DESAFIO_CODIGO:
            digitados = (int) strlen(estado.codigoDigitado);
            printf("  Codigo: [ %s", estado.codigoDigitado);
            for (i = digitados; i < (int) strlen(desafio.gabarito.codigo); i++) {
                printf("_");
            }
            printf(" ]\n\n");
            printf("  " COR_TECLA "[0-9]" COR_RESET " Digitar o codigo   " COR_TECLA "[Q]" COR_RESET
                   " Sair do computador\n");
            break;
        default:
            break;
    }
}

/* Inventario: chaves, itens coletados e pontuacao. */
void exibirInventario(void) {
    int i, id, itens = 0;

    printf("  " COR_TITULO "INVENTARIO DE %s" COR_RESET "\n", estado.jogador.nome);
    printf(LINHA_FINA);
    for (i = 0; i < TOTAL_MISSOES; i++) {
        printf("   %s[%c]" COR_RESET " %s\n", estado.jogador.chaves[i] ? COR_OK : COR_DIM,
               estado.jogador.chaves[i] ? 'X' : ' ', MISSOES[i].nomeChave);
    }

    printf("\n  Itens:\n");
    for (id = 0; id < TOTAL_OBJETOS; id++) {
        if (strlen(OBJETOS[id].itemColetado) > 0 && objetoResolvido(id)) {
            printf("   - %s\n", OBJETOS[id].itemColetado);
            itens++;
        }
    }
    if (itens == 0) {
        printf("   " COR_DIM "(nenhum item)" COR_RESET "\n");
    }

    printf("\n  Acertos: %d   Erros: %d   Pontos: %d\n\n", estado.jogador.acertos,
           estado.jogador.erros, calcularPontuacaoFinal());
    printf("  " COR_TECLA "[I]" COR_RESET " Fechar inventario\n");
}

/* Chave obtida (fim de cada missao) com a licao aprendida. */
void exibirChaveObtida(void) {
    int fase = estado.fase;

    printf("  " COR_OURO "*** %s OBTIDA! ***" COR_RESET "\n\n", MISSOES[fase].nomeChave);
    printf("  Bonus: +%d pontos. Item adicionado ao inventario.\n\n", MISSOES[fase].bonusChave);
    printf("  " COR_TITULO "Licao:" COR_RESET "\n");
    exibirLinhas(MISSOES[fase].licao, MAX_LINHAS_TEXTO);
    printf("\n  " COR_TECLA "[E]" COR_RESET " Continuar\n");
}

/* Porta final (US15): confere as chaves. */
void exibirPortaFinal(void) {
    int i;
    int todas = contarChaves(estado.jogador.chaves, TOTAL_MISSOES) == TOTAL_MISSOES;

    printf("  " COR_TITULO "PORTA FINAL - SAIDA DO SISTEMA NEXUS" COR_RESET "\n");
    printf(LINHA_FINA);
    printf("  Verificando chaves...\n\n");
    for (i = 0; i < TOTAL_MISSOES; i++) {
        printf("   %s[%s]" COR_RESET " %s\n", estado.jogador.chaves[i] ? COR_OK : COR_DIM,
               estado.jogador.chaves[i] ? "OK" : "  ", MISSOES[i].nomeChave);
    }
    if (todas) {
        printf("\n  Todas as chaves foram encontradas!\n\n");
        printf("  " COR_TECLA "[E]" COR_RESET " Abrir a porta    " COR_TECLA "[Q]" COR_RESET " Voltar\n");
    } else {
        printf("\n  A porta so abre com as %d chaves.\n\n", TOTAL_MISSOES);
        printf("  " COR_TECLA "[Q]" COR_RESET " Voltar\n");
    }
}

/* Vitoria: resumo de desempenho e "jogar novamente?". */
void exibirVitoria(void) {
    char avaliacao[TAM_LINHA];
    int pontuacao = calcularPontuacaoFinal();
    int maxima = calcularPontuacaoMaxima();
    int i;

    classificarDesempenho(pontuacao, maxima, avaliacao, TAM_LINHA);

    printf(CAIXA_TOPO);
    printf(CAIXA_ESQ COR_OK "  %-48s" COR_RESET CAIXA_DIR, "A PORTA SE ABRIU... VOCE ESCAPOU DO NEXUS!");
    printf(CAIXA_BASE);
    printf("  Parabens, %s! Voce corrigiu os erros da IA:\n", estado.jogador.nome);
    for (i = 0; i < TOTAL_MISSOES; i++) {
        printf("    - %s\n", MISSOES[i].tema);
    }
    printf("\n  Acertos:    %d\n", estado.jogador.acertos);
    printf("  Erros:      %d (-%d pontos)\n", estado.jogador.erros, estado.jogador.pontosPenalidade);
    printf("  Bonus:      +%d pontos pelas chaves\n", estado.jogador.bonusChaves);
    printf("  Pontuacao:  " COR_OURO "%d" COR_RESET " de %d\n", pontuacao, maxima);
    printf("  Avaliacao:  %s\n\n", avaliacao);
    printf("  Deseja jogar novamente?\n");
    printf("    " COR_TECLA "[1]" COR_RESET " Jogar novamente\n");
    printf("    " COR_TECLA "[2]" COR_RESET " Voltar ao menu\n");
    printf("    " COR_TECLA "[3]" COR_RESET " Sair do jogo\n");
}

/* Confirmacao antes de sair (evita sair por engano). */
void exibirConfirmacaoSaida(void) {
    if (estado.origemSaida == TELA_MENU) {
        printf("\n  Deseja realmente sair do NEXUS?\n\n");
    } else {
        printf("\n  Deseja voltar ao menu? O progresso sera perdido.\n\n");
    }
    printf("    " COR_TECLA "[S]" COR_RESET " Sim    " COR_TECLA "[N]" COR_RESET " Nao\n");
}

/* Mostra a mensagem do rodape uma unica vez, com a cor do tom. */
void exibirRodape(void) {
    if (strlen(estado.mensagem) == 0) {
        return;
    }
    printf("\n  ");
    switch (estado.tomMensagem) {
        case TOM_SUCESSO: printf(COR_OK);     break;
        case TOM_AVISO:   printf(COR_AVISO);  break;
        case TOM_ERRO:    printf(COR_ERRO);   break;
        default:          printf(COR_TITULO); break;
    }
    printf(">> %s" COR_RESET "\n", estado.mensagem);
    estado.mensagem[0] = '\0';
}

/* Monta a string com as teclas validas para a tela atual. */
void montarTeclasAceitas(char teclas[], int tamanho) {
    char opcao[2];
    int i, indice;

    copiarTextoSeguro(teclas, "", tamanho);

    switch (estado.tela) {
        case TELA_MENU:
        case TELA_VITORIA:
            copiarTextoSeguro(teclas, "123", tamanho);
            break;
        case TELA_MAPA:
            copiarTextoSeguro(teclas, "WASDEIQ", tamanho);
            break;
        case TELA_INFO:
        case TELA_CHAVE:
            copiarTextoSeguro(teclas, "E", tamanho);
            break;
        case TELA_INVENTARIO:
            copiarTextoSeguro(teclas, "IQ", tamanho);
            break;
        case TELA_CONFIRMAR_SAIDA:
            copiarTextoSeguro(teclas, "SN", tamanho);
            break;
        case TELA_PORTA_FINAL:
            if (contarChaves(estado.jogador.chaves, TOTAL_MISSOES) == TOTAL_MISSOES) {
                copiarTextoSeguro(teclas, "EQ", tamanho);
            } else {
                copiarTextoSeguro(teclas, "Q", tamanho);
            }
            break;
        case TELA_DESAFIO:
            indice = indiceDesafioAtual();
            if (indice == -1) {
                copiarTextoSeguro(teclas, "EQ", tamanho);
            } else if (OBJETOS[estado.objetoAtual].desafios[indice].tipo == DESAFIO_VERDADEIRO_FALSO) {
                copiarTextoSeguro(teclas, "VFQ", tamanho);
            } else if (OBJETOS[estado.objetoAtual].desafios[indice].tipo == DESAFIO_CODIGO) {
                copiarTextoSeguro(teclas, "0123456789Q", tamanho);
            } else {
                for (i = 0; i < contarAlternativas(estado.objetoAtual, indice); i++) {
                    opcao[0] = (char) ('1' + i);
                    opcao[1] = '\0';
                    strncat(teclas, opcao, (size_t) (tamanho - 1) - strlen(teclas));
                }
                strncat(teclas, "Q", (size_t) (tamanho - 1) - strlen(teclas));
            }
            break;
        default:
            break;                       /* instrucoes: qualquer tecla */
    }
}

/* ---------------------------------------------------------------------------
 * 6.9 PROCESSAMENTO DAS TECLAS
 * ------------------------------------------------------------------------- */

/* Encaminha a tecla para a funcao responsavel pela tela atual. */
void processarTecla(char tecla) {
    switch (estado.tela) {
        case TELA_MENU:            processarMenuPrincipal(tecla);    break;
        case TELA_MAPA:            processarMapa(tecla);             break;
        case TELA_DESAFIO:         processarResposta(tecla);         break;
        case TELA_VITORIA:         processarVitoria(tecla);          break;
        case TELA_CONFIRMAR_SAIDA: processarConfirmacaoSaida(tecla); break;
        case TELA_CHAVE:           avancarFase();                    break;
        case TELA_INSTRUCOES:      estado.tela = TELA_MENU;          break;
        case TELA_INFO:
        case TELA_INVENTARIO:
            estado.objetoAtual = NENHUM_OBJETO;
            estado.tela = TELA_MAPA;
            break;
        case TELA_PORTA_FINAL:
            estado.tela = (tecla == 'E') ? TELA_VITORIA : TELA_MAPA;
            break;
        default:
            break;
    }
}

/* Menu principal com switch-case: 1 = jogar, 2 = instrucoes, 3 = sair. */
void processarMenuPrincipal(char tecla) {
    switch (tecla) {
        case '1':
            lerNomeJogador();
            reiniciarPartida();
            estado.tela = TELA_MAPA;
            break;
        case '2':
            estado.tela = TELA_INSTRUCOES;
            break;
        case '3':
            estado.origemSaida = TELA_MENU;
            estado.tela = TELA_CONFIRMAR_SAIDA;
            break;
        default:
            definirMensagem(TOM_ERRO, "Opcao invalida. Escolha 1, 2 ou 3.");
            break;
    }
}

/* Teclas do mapa: mover, interagir, inventario e sair. */
void processarMapa(char tecla) {
    switch (tecla) {
        case 'W':
        case 'A':
        case 'S':
        case 'D':
            moverJogador(tecla);
            break;
        case 'E':
            interagir();
            break;
        case 'I':
            estado.tela = TELA_INVENTARIO;
            break;
        case 'Q':
            estado.origemSaida = TELA_MAPA;
            estado.tela = TELA_CONFIRMAR_SAIDA;
            break;
        default:
            break;
    }
}

/* Fim de jogo: 1 = jogar novamente (mesmo nome), 2 = menu, 3 = sair. */
void processarVitoria(char tecla) {
    switch (tecla) {
        case '1':
            reiniciarPartida();
            estado.tela = TELA_MAPA;
            break;
        case '2':
            estado.tela = TELA_MENU;
            break;
        case '3':
            estado.tela = TELA_ENCERRAR;
            break;
        default:
            break;
    }
}

/* S confirma a saida; N volta para a tela de origem. */
void processarConfirmacaoSaida(char tecla) {
    if (tecla == 'N') {
        estado.tela = estado.origemSaida;
    } else {
        estado.tela = (estado.origemSaida == TELA_MENU) ? TELA_ENCERRAR : TELA_MENU;
    }
}
