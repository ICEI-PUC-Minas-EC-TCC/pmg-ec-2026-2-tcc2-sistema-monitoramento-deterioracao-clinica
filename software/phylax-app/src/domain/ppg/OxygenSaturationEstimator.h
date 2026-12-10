#pragma once

#include <deque>
#include <optional>

// SpO₂ pela razão das razões, R = (AC/DC do vermelho) / (AC/DC do IR), de cada batimento
// regular: mediana dos últimos 8 R, multiplicada pelo ganho do sensor e convertida pela curva
// empírica do design de referência da Maxim (RD117), SpO₂ = −45,060·R² + 30,354·R + 94,845.
// O ganho corrige o R deste sensor e invólucro, mais baixo que o do design de referência: sem
// ele, o R típico (~0,34) cai no pico da curva e a SpO₂ fica presa em 100. O R depende da luz
// ambiente (dedo descoberto chegou a 0,47): o sensor deve ficar coberto. Não é calibrada
// clinicamente.
class OxygenSaturationEstimator
{
public:
    void addBeat(double infraredAmplitude, double redAmplitude, double infraredDc, double redDc);

    // vazio enquanto há menos de 4 batimentos com R plausível (0,2 a 2)
    std::optional<int> oxygenSaturation() const;

    // Ganho provisório: leva o R típico deste sensor (0,34, teste de 24/11) aos 97% que o monitor
    // DX 2020 mostrou no mesmo dedo (docs/validation/dx2020-comparison.csv). A refazer com o traço gravado junto
    // de um oxímetro de referência (spo2-ratio-export).
    static constexpr double RatioGain = 1.74;

    // mediana dos últimos R, sem o ganho; vazio nas mesmas condições
    std::optional<double> ratio() const;

private:
    std::deque<double> m_ratios;
};
