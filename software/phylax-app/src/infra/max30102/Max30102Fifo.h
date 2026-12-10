#pragma once

#include "domain/ppg/PpgSample.h"

#include <cstdint>

namespace Max30102Fifo
{

constexpr int Depth = 32;
constexpr int BytesPerSample = 6;
constexpr uint8_t PointerMask = 0x1F;
constexpr uint32_t SampleMask = 0x3FFFF;

int availableSampleCount(uint8_t writePointer, uint8_t readPointer, uint8_t overflowCounter);

uint32_t channelValue(const uint8_t* bytes);

PpgSample decodeSample(const uint8_t* bytes);
}
