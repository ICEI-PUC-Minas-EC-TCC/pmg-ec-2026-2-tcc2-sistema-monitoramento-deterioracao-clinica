#pragma once

#include <deque>

class PlethysmographyDisplay
{
public:
    double value(double filteredInfrared);

private:
    std::deque<double> m_recent;
};
