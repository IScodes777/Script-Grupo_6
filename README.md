# Benchmark de Pipeline, Desvios e Previsão (`Script-gupo_6`)

Script experimental em linguagem C desenvolvido para investigar o impacto da ordenação/aleatoriedade dos dados e da dependência entre instruções no tempo de execução por iteração e na penalidade estimada em ciclos de clock causada por falhas de previsão de desvio.

## Contexto Acadêmico

* **Disciplina:** Arquitetura de Computadores (`2º ADS` — IFPI Campus Paulistana)
* **Tema:** `6. Pipeline, desvios e previsão`[cite: 1]
* **Grupo:** G6[cite: 1]

---

## Requisitos

* Sistema operacional compatível com POSIX/Linux (utiliza `clock_gettime(CLOCK_MONOTONIC)` e `uname`)
* Compilador `gcc` com suporte à biblioteca matemática (`-lm`)

---

## Compilação

Para compilar o código-fonte com otimizações e avisos habilitados, execute:

```bash
gcc -O2 -Wall -Wextra Script-gupo_6.c -o Script-gupo_6 -lm

./Script-gupo_6
