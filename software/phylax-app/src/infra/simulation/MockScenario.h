#pragma once

#include "domain/patient/PatientSession.h"
#include "domain/vital-signs/VitalSigns.h"

namespace MockScenario
{

VitalSigns initialVitals();

PatientSession createSession();
}
