// Reprocessa um traço gravado pelo app (MONITOR_NEWS2_TRACE) com o mesmo PpgProcessor e exporta,
// a cada segundo de contato, a razão R da SpO₂ e o valor que a curva atual daria. Serve para
// calibrar a curva contra um oxímetro de referência: o R não aparece na tela do app.
//
// Uso: spo2-ratio-export <traço.csv> <saída.csv>
// Saída: tempo_s (desde a abertura do app), contato, razao_r, spo2_curva_atual

#include "application/monitoring/PpgProcessor.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{

constexpr long ExportIntervalMilliseconds = 1000;

std::vector<std::string> splitCsv(const std::string& line)
{
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while(std::getline(stream, field, ','))
    {
        fields.push_back(field);
    }
    return fields;
}

}

int main(int argumentCount, char** arguments)
{
    if(argumentCount != 3)
    {
        std::fprintf(stderr, "uso: %s <traço.csv> <saída.csv>\n", arguments[0]);
        return 2;
    }
    std::ifstream input(arguments[1]);
    if(!input)
    {
        std::fprintf(stderr, "não abriu %s\n", arguments[1]);
        return 1;
    }
    std::ofstream output(arguments[2]);
    output << "tempo_s,contato,razao_r,spo2_curva_atual\n";

    PpgProcessor processor;
    long nextExportMilliseconds = 0;
    std::string line;
    while(std::getline(input, line))
    {
        const std::vector<std::string> fields = splitCsv(line);
        if(fields.size() < 4 || fields[0] != "s")
        {
            continue;
        }
        const long milliseconds = std::stol(fields[1]);
        PpgSample sample;
        sample.red = uint32_t(std::stoul(fields[2]));
        sample.infrared = uint32_t(std::stoul(fields[3]));
        processor.addSample(sample);

        if(milliseconds < nextExportMilliseconds)
        {
            continue;
        }
        nextExportMilliseconds = milliseconds + ExportIntervalMilliseconds;
        const std::optional<double> ratio = processor.oxygenSaturationRatio();
        const std::optional<int> saturation = processor.oxygenSaturation();
        output << milliseconds / 1000.0 << ',' << int(processor.hasFingerContact()) << ',';
        if(ratio)
        {
            output << *ratio;
        }
        output << ',';
        if(saturation)
        {
            output << *saturation;
        }
        output << '\n';
    }
    return 0;
}
