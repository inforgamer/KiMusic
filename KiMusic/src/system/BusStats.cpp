// =============================================================================
//  system/BusStats.cpp  -  Implementacao (ver BusStats.hpp)
// =============================================================================
#include "system/BusStats.hpp"

namespace BusStats
{
    volatile uint32_t maxUs[PATH_COUNT] = {};
    volatile uint32_t sdErrors = 0;
}
