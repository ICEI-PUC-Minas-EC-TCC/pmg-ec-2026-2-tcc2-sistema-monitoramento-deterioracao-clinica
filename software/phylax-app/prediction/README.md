# Preditor de deterioração

O app roda a predição com o código Python do `machine-learning`, sem tradução: a cada bloco de
5 min fechado, a partir de 1 h 20 do início do monitoramento (20 min de estabilização e 1 h de blocos), ele inicia `python3 predict_deterioration.py`, manda as horas
pelo stdin, lê o resultado no stdout e o processo encerra
(`src/infra/prediction/PythonProcessPredictor`).

| Arquivo | Origem |
|---|---|
| `edge/news2Predictor.py`, `edge/model/`, `edge/requirements.txt` | cópia sem alterações de `machine-learning/edge/` (commit `a6baeee` da `master`, Pedro Caillaux) |
| `predict_deterioration.py` | entrada do app: lê as horas, alimenta o `StreamingNews2Predictor` e imprime o resultado |

Entrada e saída do `predict_deterioration.py`:

```sh
echo '{"horas": [
  {"Resp": 18, "O2Sat": 96, "SBP": 125, "HR": 88, "Temp": 37.2, "FiO2": 0.21},
  {"Resp": 23, "O2Sat": 93, "SBP": 108, "HR": 104, "Temp": 38.1, "FiO2": 0.21}
]}' | python3 predict_deterioration.py
# {"probabilidade": 0.8539214134216309, "alerta": true, "limiar": 0.45142972469329834, ...}
```

Duas leituras, em ordem: t-1 e t, com `null` para o sinal vital nunca medido (o
`StreamingNews2Predictor` repete o último valor, como no treino). O app manda o bloco de 5 min
que acabou de fechar como t e o bloco de 1 h antes como t-1. Sem t e t-1 a saída é `{"probabilidade": null, "faltando": [...]}`; em erro, mensagem no stderr e
código 1.

Dependências: Python 3.12 (ou mais novo) com numpy, scipy e xgboost 3.3.0, a versão do treino.
Na imagem do Buildroot elas vêm do pacote `python-prediction-wheels`. Ao exportar um modelo novo
no `machine-learning`, copie de novo a pasta `edge/` para cá.
