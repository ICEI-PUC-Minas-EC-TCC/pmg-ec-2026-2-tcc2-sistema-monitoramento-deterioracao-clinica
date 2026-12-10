# MAX30102: i2c-dev × driver IIO

Comparação feita em 04/11/2026 numa Raspberry Pi 3B+ (kernel 6.6.28), com um voluntário em
repouso. Segmentos de 75 s alternando as duas formas de leitura, em duas rodadas.

| Métrica | i2c-dev | IIO |
|---|---|---|
| Atraso sensor → app | 0–80 ms | ~300 ms |
| CPU do leitor | 0,22% | 0,25% |
| SNR cardíaco | 16,1 dB | 16,3 dB |
| FC | 70,1 bpm | 70,1 bpm |
| SpO₂ | 99–100% | 99,8–100% |
| FR | 18,0 irpm | 17,9 irpm |
| Falhas | 0 em 4 segmentos | 1 em 5 (nenhuma amostra em 75 s) |

Escolhido o i2c-dev: mesma medida, menos atraso e nenhuma falha.

`scripts/` tem os protocolos executados na Pi, a análise (`analisar.py`) e o `replay_ppg.cpp`,
que passa uma gravação pelo `PpgProcessor`. O gravador e o backend IIO usados no estudo estão na
tag `estudo-i2cdev-iio` de
https://github.com/Magno-Al/pmg-ec-2026-tcc-news2-embedded-system/tree/estudo-i2cdev-iio.
As gravações (`data/`) são dado do voluntário e não estão no repositório.
