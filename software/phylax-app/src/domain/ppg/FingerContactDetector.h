#pragma once

#include <cstdint>

class FingerContactDetector
{
public:
    bool update(uint32_t infrared);

    bool hasContact() const { return m_hasContact; }

private:
    bool m_hasContact = false;
    int m_candidateCount = 0;
};
