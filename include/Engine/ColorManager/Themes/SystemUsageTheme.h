#ifndef SYSTEMUSAGETHEME_H
#define SYSTEMUSAGETHEME_H


#include <vector>
#include "Engine/ColorManager/DynamicColorRules/UsageColorThreshold.h"


struct SystemUsageTheme {
    std::vector<UsageColorThreshold> thresholds;
};


#endif // SYSTEMUSAGETHEME_H