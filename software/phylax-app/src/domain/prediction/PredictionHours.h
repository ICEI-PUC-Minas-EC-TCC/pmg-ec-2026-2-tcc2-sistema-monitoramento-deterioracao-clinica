#pragma once

#include "domain/prediction/HourlyVitals.h"

#include <vector>

// Entrada do modelo de predição a partir dos blocos de 5 min. O modelo foi treinado com a hora
// atual (t) e a anterior (t-1): aqui t é o bloco que acabou de fechar e t-1, o bloco de 1 h
// antes (na primeira predição, com só 1 h de blocos, o mais antigo deles), de modo que a
// predição se renova a cada bloco. Um sinal vital sem medida no bloco recebe o último valor
// medido antes dele (a PA digitada uma vez, por exemplo), como o forward-fill do treino.
namespace PredictionHours
{

constexpr qint64 HourMilliseconds = 3'600'000;

// t-1 e t, nessa ordem; vazio sem nenhum bloco anterior ao último
std::vector<HourlyVitals> endingWith(
    const std::vector<VitalsBlock>& blocks,
    qint64 latestBlockStart
);

}
