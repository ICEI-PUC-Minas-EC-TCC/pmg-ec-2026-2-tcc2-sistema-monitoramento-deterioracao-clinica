# PpgProcessor × ppg-pipeline

Comparação dos dois algoritmos de FC, SpO₂ e FR. Base BIDMC (53 registros reduzidos a 25 Hz) e
uma gravação de 120 s do MAX30102 no dedo.

| | PpgProcessor | ppg-pipeline |
|---|---|---|
| Cálculo | contínuo, a cada batimento | janelas de 60 s, a cada 5 s |
| Detector de batimentos | máximo local | MSPTD |
| FC na BIDMC (erro mediano) | 3,21 bpm | **1,49 bpm** |
| FR na BIDMC (erro mediano) | **2,77 irpm** | 3,61 irpm |
| Cobertura da FR na BIDMC | **91%** | 49% |
| FC no dedo (referência ~64 bpm) | mediana 64, erros ao encostar o dedo | **mediana 65, sem erros** |
| FR no dedo (referência ~12,6 irpm) | **14 irpm** | 6–7,5 irpm (onda de Mayer) |
| SpO₂ no dedo | 97–100% | 96–98% |
| Primeira FC | ~5 s | ~35 s |

No app: FC pelo ppg-pipeline a 100 Hz; SpO₂, FR, detecção de dedo e curvas pelo PpgProcessor.
