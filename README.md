# Benchmark de Pipeline, Desvios e Previsão (`Script-gupo_6`)

Script experimental em linguagem C desenvolvido para investigar o impacto da ordenação/aleatoriedade dos dados e da dependência entre instruções no tempo de execução por iteração e na penalidade estimada em ciclos de clock causada por falhas de previsão de desvio.

## Contexto Acadêmico

* **Disciplina:** Arquitetura de Computadores (`2º ADS` — IFPI Campus Paulistana)
* **Tema:** `6. Pipeline, desvios e previsão`
* **Grupo:** G6

---

## Requisitos

* Sistema operacional compatível com POSIX/Linux (utiliza `clock_gettime(CLOCK_MONOTONIC)` e `uname`)
* Compilador `gcc` com suporte à biblioteca matemática (`-lm`)

---

## Compilação

Para compilar o código-fonte com otimizações e avisos habilitados, execute no Linux:

```bash
gcc -O2 -Wall -Wextra Script-gupo_6.c -o pipeline_multi -lm
./pipeline_multi

```
Para sistemas Windows dentro dos VS code, ultilize:

```bash

cl /O2 /W3 Script-gupo_6.c advapi32.lib
pipeline_multi.exe
```
## Contribuição Individual e Uso de IA
A divisão de atividades entre os integrantes do Grupo G6 e a declaração de uso de Inteligência Artificial encontram-se registradas em [Documentações](Documentações).
