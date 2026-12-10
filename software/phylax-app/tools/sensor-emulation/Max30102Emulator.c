// Emula um MAX30102 para o app sem o sensor ligado, carregado com LD_PRELOAD. Intercepta a
// abertura da /dev/i2c-1 e os ioctl(I2C_RDWR) que o app faz e responde como o chip: PART_ID,
// ponteiros da FIFO e a FIFO de 32 posições enchendo a 100 Hz com um PPG sintético (FC 72 bpm,
// modulação respiratória de 15 irpm, R ≈ 0,59). Serve para comparar o desempenho do app em
// sistemas operacionais diferentes com a mesma carga de aquisição e processamento.
//
// Compilação: gcc -O2 -shared -fPIC -o libmax30102emulator.so Max30102Emulator.c -ldl -lm
// Uso:        LD_PRELOAD=/caminho/libmax30102emulator.so ./monitor-news2

#define _GNU_SOURCE

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define EMULATED_DEVICE "/dev/i2c-1"
#define SENSOR_ADDRESS 0x57
#define FIFO_DEPTH 32
#define SAMPLE_RATE_HZ 100.0
#define BYTES_PER_SAMPLE 6

#define REGISTER_FIFO_WRITE_POINTER 0x04
#define REGISTER_FIFO_OVERFLOW_COUNTER 0x05
#define REGISTER_FIFO_READ_POINTER 0x06
#define REGISTER_FIFO_DATA 0x07
#define REGISTER_MODE_CONFIG 0x09
#define REGISTER_PART_ID 0xFF
#define PART_ID 0x15
#define MODE_RESET 0x40

#define HEART_RATE_HZ (72.0 / 60.0)
#define RESPIRATORY_RATE_HZ (15.0 / 60.0)
#define INFRARED_DC 120000.0
#define INFRARED_AC 1200.0
#define RED_DC 100000.0
#define RED_AC 590.0

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_emulatedDescriptor = -1;
static uint8_t g_registers[256];
static double g_startSeconds = -1.0;
static uint64_t g_consumedSamples = 0;
static uint8_t g_overflowCount = 0;
static uint32_t g_noiseState = 12345;

static double monotonicSeconds(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec + now.tv_nsec / 1e9;
}

static double noise(void)
{
    g_noiseState = g_noiseState * 1103515245u + 12345u;
    return ((g_noiseState >> 8) & 0xFFFF) / 65535.0 - 0.5;
}

static double pulseShape(double phase)
{
    const double systolic = exp(-pow((phase - 0.20) / 0.10, 2.0));
    const double dicrotic = 0.12 * exp(-pow((phase - 0.42) / 0.10, 2.0));
    return systolic + dicrotic;
}

static void sampleAt(uint64_t index, uint32_t* red, uint32_t* infrared)
{
    const double seconds = index / SAMPLE_RATE_HZ;
    const double breathing = sin(2.0 * M_PI * RESPIRATORY_RATE_HZ * seconds);
    // fase integrada da FC, que varia ±3% com a respiração (arritmia sinusal respiratória)
    const double breathingAngle = 2.0 * M_PI * RESPIRATORY_RATE_HZ * seconds;
    const double phaseDeviation =
        0.03 * HEART_RATE_HZ / (2.0 * M_PI * RESPIRATORY_RATE_HZ) * (1.0 - cos(breathingAngle));
    const double heartPhase = fmod(HEART_RATE_HZ * seconds + phaseDeviation, 1.0);
    const double pulse = pulseShape(heartPhase) * (1.0 + 0.08 * breathing);
    const double baseline = 1.0 + 0.004 * breathing;
    *infrared = (uint32_t)(INFRARED_DC * baseline - INFRARED_AC * pulse + 20.0 * noise());
    *red = (uint32_t)(RED_DC * baseline - RED_AC * pulse + 20.0 * noise());
}

static uint64_t producedSamples(void)
{
    if(g_startSeconds < 0.0)
    {
        return 0;
    }
    return (uint64_t)((monotonicSeconds() - g_startSeconds) * SAMPLE_RATE_HZ);
}

static void dropOverflowedSamples(uint64_t produced)
{
    if(produced - g_consumedSamples > FIFO_DEPTH)
    {
        const uint64_t lost = produced - g_consumedSamples - FIFO_DEPTH;
        g_overflowCount = lost > 31 ? 31 : (uint8_t)lost;
        g_consumedSamples = produced - FIFO_DEPTH;
    }
}

static void readRegisters(uint8_t reg, uint8_t* destination, uint16_t length)
{
    const uint64_t produced = producedSamples();
    dropOverflowedSamples(produced);
    if(reg == REGISTER_FIFO_DATA)
    {
        const uint16_t sampleCount = length / BYTES_PER_SAMPLE;
        for(uint16_t sample = 0; sample < sampleCount; ++sample)
        {
            uint32_t red = 0;
            uint32_t infrared = 0;
            sampleAt(g_consumedSamples++, &red, &infrared);
            uint8_t* bytes = destination + sample * BYTES_PER_SAMPLE;
            bytes[0] = (red >> 16) & 0x03;
            bytes[1] = (red >> 8) & 0xFF;
            bytes[2] = red & 0xFF;
            bytes[3] = (infrared >> 16) & 0x03;
            bytes[4] = (infrared >> 8) & 0xFF;
            bytes[5] = infrared & 0xFF;
        }
        g_overflowCount = 0;
        return;
    }
    for(uint16_t offset = 0; offset < length; ++offset)
    {
        const uint8_t address = (uint8_t)(reg + offset);
        switch(address)
        {
            case REGISTER_FIFO_WRITE_POINTER:
                destination[offset] = produced % FIFO_DEPTH;
                break;
            case REGISTER_FIFO_OVERFLOW_COUNTER:
                destination[offset] = g_overflowCount;
                break;
            case REGISTER_FIFO_READ_POINTER:
                destination[offset] = g_consumedSamples % FIFO_DEPTH;
                break;
            case REGISTER_PART_ID:
                destination[offset] = PART_ID;
                break;
            default:
                destination[offset] = g_registers[address];
                break;
        }
    }
}

static void writeRegister(uint8_t reg, uint8_t value)
{
    g_registers[reg] = value;
    if(reg == REGISTER_MODE_CONFIG && (value & MODE_RESET))
    {
        g_startSeconds = monotonicSeconds();
        g_consumedSamples = 0;
        g_overflowCount = 0;
    }
}

static int handleTransfer(struct i2c_rdwr_ioctl_data* transfer)
{
    pthread_mutex_lock(&g_lock);
    int result = (int)transfer->nmsgs;
    if(transfer->nmsgs == 1 && !(transfer->msgs[0].flags & I2C_M_RD)
       && transfer->msgs[0].len == 2)
    {
        writeRegister(transfer->msgs[0].buf[0], transfer->msgs[0].buf[1]);
    }
    else if(transfer->nmsgs == 2 && transfer->msgs[0].len == 1
            && (transfer->msgs[1].flags & I2C_M_RD))
    {
        readRegisters(transfer->msgs[0].buf[0], transfer->msgs[1].buf, transfer->msgs[1].len);
    }
    else
    {
        errno = EIO;
        result = -1;
    }
    pthread_mutex_unlock(&g_lock);
    return result;
}

static int openEmulated(void)
{
    static int (*realOpen)(const char*, int, ...) = NULL;
    if(!realOpen)
    {
        realOpen = dlsym(RTLD_NEXT, "open");
    }
    const int descriptor = realOpen("/dev/null", O_RDWR);
    pthread_mutex_lock(&g_lock);
    g_emulatedDescriptor = descriptor;
    pthread_mutex_unlock(&g_lock);
    return descriptor;
}

static int forwardOpen(const char* symbol, const char* path, int flags, va_list arguments)
{
    int (*realOpen)(const char*, int, ...) = dlsym(RTLD_NEXT, symbol);
    if(flags & (O_CREAT | O_TMPFILE))
    {
        const mode_t mode = va_arg(arguments, mode_t);
        return realOpen(path, flags, mode);
    }
    return realOpen(path, flags);
}

int open(const char* path, int flags, ...)
{
    if(strcmp(path, EMULATED_DEVICE) == 0)
    {
        return openEmulated();
    }
    va_list arguments;
    va_start(arguments, flags);
    const int result = forwardOpen("open", path, flags, arguments);
    va_end(arguments);
    return result;
}

int open64(const char* path, int flags, ...)
{
    if(strcmp(path, EMULATED_DEVICE) == 0)
    {
        return openEmulated();
    }
    va_list arguments;
    va_start(arguments, flags);
    const int result = forwardOpen("open64", path, flags, arguments);
    va_end(arguments);
    return result;
}

int ioctl(int descriptor, unsigned long request, ...)
{
    va_list arguments;
    va_start(arguments, request);
    void* argument = va_arg(arguments, void*);
    va_end(arguments);
    if(descriptor >= 0 && descriptor == g_emulatedDescriptor)
    {
        if(request == I2C_RDWR)
        {
            return handleTransfer((struct i2c_rdwr_ioctl_data*)argument);
        }
        return 0;
    }
    static int (*realIoctl)(int, unsigned long, ...) = NULL;
    if(!realIoctl)
    {
        realIoctl = dlsym(RTLD_NEXT, "ioctl");
    }
    return realIoctl(descriptor, request, argument);
}

int close(int descriptor)
{
    pthread_mutex_lock(&g_lock);
    if(descriptor == g_emulatedDescriptor)
    {
        g_emulatedDescriptor = -1;
    }
    pthread_mutex_unlock(&g_lock);
    static int (*realClose)(int) = NULL;
    if(!realClose)
    {
        realClose = dlsym(RTLD_NEXT, "close");
    }
    return realClose(descriptor);
}
