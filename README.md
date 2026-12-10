# Phylax

**Dispositivo de baixo custo para monitoramento contínuo do NEWS2 e predição de deterioração na
borda**

Trabalho de Conclusão de Curso em Engenharia de Computação, PUC Minas, 2026. Artigo:
[`docs/article/article.pdf`](docs/article/article.pdf).

O Phylax é um monitor de beira de leito para enfermarias. Mede FC, SpO₂, FR e temperatura,
calcula o NEWS2 e estima a probabilidade de o paciente atingir NEWS2 ≥ 5 nas próximas 6 horas.
Tudo roda numa Raspberry Pi 3B+ com Linux gerado pelo Buildroot, sem servidor externo.

> Protótipo acadêmico, sem validação clínica. Não deve ser usado para decisões sobre pacientes.

| Parâmetro do NEWS2 | Origem |
|---|---|
| FC, SpO₂ e FR | MAX30102 (fotopletismografia) |
| Temperatura | DS18B20 |
| PA sistólica e O₂ suplementar | registro manual na tela |
| Nível de consciência | não contemplado |

## Repositório

| Pasta | Conteúdo |
|---|---|
| [`software/phylax-app/`](software/phylax-app/) | aplicação Qt 6 / C++ do monitor |
| [`software/ppg-pipeline/`](software/ppg-pipeline/) | biblioteca de processamento do PPG, usada pela aplicação |
| [`machine-learning/`](machine-learning/) | treino e avaliação dos modelos e preditor da Raspberry Pi |
| [`buildroot/`](buildroot/) | imagem Linux do dispositivo |
| [`firmware/`](firmware/) | programas de bancada dos sensores e estudo i2c-dev × IIO |
| [`hardware/`](hardware/) | esquemático (KiCad), BOM e invólucro (CAD e fotos de montagem) |
| [`docs/`](docs/) | artigo, slides, fotos e vídeos dos testes e dados de validação |

## Hardware

| Componente | Conexão |
|---|---|
| Raspberry Pi 3B+ | |
| MAX30102 | I²C (GPIO2 e GPIO3) |
| DS18B20 | 1-Wire (GPIO4, pull-up de 4,7 kΩ) |
| Display de 7" com toque | HDMI e USB |
| Fonte de 5,1 V e 2,5 A | micro-USB |
| Case de alumínio com ventiladores | |
| Invólucro impresso em ABS | |

Custo aproximado: R$ 700,00. Lista de compras em [`hardware/electrical/bom.csv`](hardware/electrical/bom.csv).

## Imagem do cartão SD

```sh
git clone --recurse-submodules https://github.com/ICEI-PUC-Minas-EC-TCC/pmg-ec-2026-2-tcc2-sistema-monitoramento-deterioracao-clinica.git
cd pmg-ec-2026-2-tcc2-sistema-monitoramento-deterioracao-clinica/buildroot
make
make flash SD=/dev/sdX
```

O Wi-Fi lê `buildroot/external/rootfs-overlay/etc/wpa_supplicant.conf`, que não está no
repositório por conter a senha da rede. Crie o arquivo antes do `make`:

```
ctrl_interface=/var/run/wpa_supplicant
update_config=1
country=BR

network={
    ssid="nome-da-rede"
    psk="senha"
}
```

A configuração do display do Qt fica em `/etc/qt5/eglfs_kms.json` (o nome da pasta vem da
versão anterior, com Qt 5; a imagem usa Qt 6 e aponta para esse arquivo por
`QT_QPA_EGLFS_KMS_CONFIG`).

## Resultados

Modelo (base PhysioNet/CinC Challenge 2019, teste com 226.655 registros de 7.735 pacientes):

| Métrica | XGBoost | Random Forest | SVM |
|---|---|---|---|
| AUROC | **0,8732** | 0,8705 | 0,8698 |
| AUPRC | **0,8447** | 0,8406 | 0,8400 |
| Sensibilidade | 0,8128 | **0,8139** | 0,8134 |
| F1-score | **0,7575** | 0,7550 | 0,7542 |

Sistema operacional, na mesma Raspberry Pi 3B+:

| | Phylax | Raspberry Pi OS Lite |
|---|---|---|
| Armazenamento | 513 MB | 2.016 MB |
| Pacotes | 66 | 635 |
| Tempo até a aplicação | 10,3 s | 28,0 s |
| RAM com a aplicação | 129 MB | 258 MB |

Medições contra o monitor DX 2020 e um termômetro digital em
[`docs/validation/`](docs/validation/).

## Limitações

- O nível de consciência não entra no escore nem no alvo do modelo.
- PA sistólica e O₂ suplementar dependem de registro manual.
- O modelo foi treinado com dados de UTI; o dispositivo é para enfermaria.
- A FR não foi comparada com equipamento de referência.
- O buzzer ainda não é acionado pela aplicação; os alarmes aparecem na tela e no console.

## Autores

- Alberto Magno Machado
- Gabriel Luís Pinto Cecconello
- Paula Cristina Talim Gonçalves
- Pedro Henrique de Rezende Santos Caillaux
- Rafael Vicente de Souza e Paula

Orientador: Felipe Augusto Lara Soares

![QR code do repositório](docs/repo-qrcode.png)
