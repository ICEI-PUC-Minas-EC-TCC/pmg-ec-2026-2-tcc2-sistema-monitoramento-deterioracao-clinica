# Firmware de bancada

Programas usados para testar os sensores no equipamento antes da integração no app.

- `max30102-heart-rate-test/`: lê o MAX30102 pela `/dev/i2c-1` e imprime a FC a cada segundo.
- `pipeline-window-benchmark/`: tempo de cálculo de uma janela do `ppg-pipeline` na Raspberry Pi.
- `i2cdev-vs-iio-study/`: comparação entre ler o MAX30102 pelo i2c-dev e pelo driver IIO do kernel.

Leitura a 100 Hz pelo i2c-dev, medida na Raspberry Pi 3B+ em 24/11/2026: taxa real de 99,3 Hz,
3 amostras perdidas, só na abertura do app, e janela do `ppg-pipeline` em 68,5 ms de média.
