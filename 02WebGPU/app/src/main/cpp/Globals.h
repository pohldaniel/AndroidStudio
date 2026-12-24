#pragma once

#include <memory>
#include <Physics/Physics.h>
#include "Clock.h"

#define FIXED_STEP 0.0166666666666667f
#define MAX_DELTA_TIME FIXED_STEP * 2.0f
class AndroidGamepad;
namespace Globals {
    extern std::unique_ptr<Physics> physics;
    extern Clock clock;
}