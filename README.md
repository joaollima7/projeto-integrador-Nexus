<p align="center"><img width="1316" height="912" alt="image" src="https://github.com/user-attachments/assets/6096c153-6d2b-47fe-a0ac-a42d895e7dbc" />

## 📑 Sumário

- [📖 Sobre o jogo](#-sobre-o-jogo)
- [🎯 Objetivo](#-objetivo)
- [⭐ Principais características](#-principais-características)
- [🕹️ Controles](#️-controles)
- [🗺️ Como funciona a aventura](#️-como-funciona-a-aventura)
- [🧩 Sistema de jogo](#-sistema-de-jogo)
- [🛠️ Tecnologias](#️-tecnologias)
- [📥 Baixar e jogar](#-baixar-e-jogar)
- [▶️ Como compilar e executar no VS Code](#️-como-compilar-e-executar-no-vs-code)
- [💻 Documentação de PIF (Unidade 2)](#-documentação-de-pif-unidade-2)
- [🤝 Como contribuir](#-como-contribuir)
- [📚 Documentação de FDS](#-documentação-de-fds)
- [👥 Integrantes](#-integrantes)
- [🚀 Proposta do projeto](#-proposta-do-projeto)
- [📎 Anexos](#-anexos)

---

## 📖 Sobre o jogo

**NEXUS** é um jogo educativo de aventura e exploração desenvolvido para ser executado diretamente no terminal, com um visual colorido.

O jogador fica preso dentro de um sistema controlado por uma Inteligência Artificial chamada **NEXUS**. Para conseguir escapar, será necessário explorar os mapas, encontrar pistas, investigar computadores, resolver problemas e coletar três chaves de segurança.

Durante a aventura, o jogador entra em contato com conceitos importantes relacionados ao uso da Inteligência Artificial, como:

- 🧠 Informações falsas e alucinações;
- 🔐 Privacidade e proteção de dados;
- ⚖️ Viés e decisões injustas;
- 🤖 Decisões automatizadas.

A proposta é transformar esses assuntos em uma experiência simples e interativa, utilizando exploração e resolução de situações dentro do próprio jogo.

---

## 🎯 Objetivo

O objetivo principal é conseguir as três chaves de segurança:

- 🔑 Chave da Verdade
- 🔑 Chave da Privacidade
- 🔑 Chave da Justiça

Depois de conseguir todas elas, o jogador precisa chegar até a porta de saída para escapar do sistema NEXUS.

---

## ⭐ Principais características

- 🎮 Aventura e exploração em modo terminal, com cores e molduras para deixar a tela mais bonita;
- 🗺️ Mapas diferentes em cada fase;
- 🚶 Movimentação pelo mapa;
- 🔎 Exploração e descoberta de pistas;
- 💻 Interação com computadores e arquivos;
- 🔑 Sistema de itens e chaves;
- 💬 Retorno imediato a cada resposta (acerto ou erro), com explicação do erro;
- 🏆 Sistema de pontuação com acertos, penalidades e bônus por chaves;
- 📋 Resumo de desempenho ao final da aventura;
- 🧠 Conteúdo educativo sobre Inteligência Artificial;
- 🚪 Fase final com objetivo de escapar do sistema.

---

## 🕹️ Controles

O jogo utiliza comandos simples para facilitar a navegação. **Não é preciso apertar ENTER:** o jogo reage assim que você aperta a tecla. Letras maiúsculas e minúsculas funcionam.

| Tecla | Função |
|:---:|---|
| `W` | Mover para cima |
| `S` | Mover para baixo |
| `A` | Mover para a esquerda |
| `D` | Mover para a direita |
| `E` | Interagir com objetos, computadores e arquivos (quando estiver ao lado deles) |
| `I` | Abrir o inventário |
| `Q` | Sair (pede confirmação; ao voltar ao menu, o progresso é perdido) |

> As setas do teclado não são usadas: o movimento é feito apenas com `W`, `A`, `S` e `D`. Teclas que não servem para a tela atual são ignoradas e o jogo avisa, sem travar.

**Símbolos do mapa:**

| Símbolo | Significado |
|:---:|---|
| `●` | Jogador |
| `██` | Parede |
| `·` | Chão |
| `?` | Pista |
| `C` | Computador |
| `A` | Arquivo |
| `D` | Porta |
| `/` | Porta aberta |
| `K` | Chave |

> 💡 **Dica:** explore o mapa com atenção. Algumas informações importantes estão espalhadas pelo cenário.

---

## 🗺️ Como funciona a aventura

A aventura é dividida em três fases principais e uma etapa final.

### 🧠 Fase 1 — Central da Verdade

O sistema NEXUS apresenta informações incorretas nos computadores da sala.

O jogador deve:

1. Explorar a sala e encontrar a pista;
2. Investigar o computador C1 e julgar se as afirmações da IA são verdadeiras ou falsas;
3. Corrigir o filtro de confiança do computador C2, completando uma tabela-verdade;
4. Abrir a porta, que só destranca depois que C1 e C2 estiverem corrigidos;
5. Coletar a Chave da Verdade.

**Tema:** informações falsas e confiabilidade das informações geradas por IA, com noções de lógica (verdadeiro e falso, negação e conjunção).

### 🔐 Fase 2 — Setor de Privacidade

O sistema está armazenando informações pessoais que não são necessárias para realizar suas tarefas.

O jogador deve:

1. Explorar o setor e examinar os arquivos;
2. Guardar apenas o dado necessário para a missão, sem coletar dados pessoais;
3. Digitar o código de acesso no computador bloqueado;
4. Coletar a Chave da Privacidade.

**Tema:** privacidade e uso responsável de dados.

### ⚖️ Fase 3 — Núcleo da Justiça

O sistema de decisões da NEXUS está utilizando uma informação inadequada para tomar uma decisão.

O jogador deve:

1. Encontrar uma pista;
2. Ver os resultados da IA no computador C2;
3. Analisar os critérios usados pela IA no computador C1 e identificar o inadequado;
4. Corrigir o sistema de decisão;
5. Coletar a Chave da Justiça.

**Tema:** viés e decisões automatizadas.

### 🚪 Fase Final — Escape

Depois de conseguir as três chaves, o jogador finalmente pode chegar à porta de saída.
