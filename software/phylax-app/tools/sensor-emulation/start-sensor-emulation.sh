#!/bin/sh
#
# Prepara a Raspberry Pi para rodar o app sem os sensores, para o teste de desempenho:
# - DS18B20: um w1_slave falso (36,6 °C) montado por cima de /sys/bus/w1/devices
#   (o diretório existe com o overlay w1-gpio ativo no config.txt);
# - MAX30102: emulado dentro do processo do app por libmax30102emulator.so (LD_PRELOAD).
#
# Cada linha que o app imprime sai com o uptime do kernel na frente, e a primeira linha do log
# é o uptime em que o app foi aberto: dá o tempo de boot até o app e até a 1ª leitura do sensor.
#
# Uso: start-sensor-emulation.sh <libmax30102emulator.so> <log> <app> [argumentos do app]

EMULATOR="$1"
LOG="$2"
shift 2

FAKE_DEVICES=/run/fake-w1
FAKE_SENSOR="$FAKE_DEVICES/28-0000000e0001"

uptime_seconds()
{
    cut -d' ' -f1 /proc/uptime
}

mkdir -p "$FAKE_SENSOR"
printf '%s\n%s\n' \
    '4a 02 4b 46 7f ff 06 10 0c : crc=0c YES' \
    '4a 02 4b 46 7f ff 06 10 0c t=36600' > "$FAKE_SENSOR/w1_slave"
if ! grep -q " /sys/bus/w1/devices " /proc/mounts; then
    mount --bind "$FAKE_DEVICES" /sys/bus/w1/devices
fi

echo "$(uptime_seconds) app iniciado" > "$LOG"
LD_PRELOAD="$EMULATOR" "$@" 2>&1 | while IFS= read -r line; do
    echo "$(uptime_seconds) $line"
done >> "$LOG"
