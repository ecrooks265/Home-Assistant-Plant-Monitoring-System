#pragma once
// Picks the per-plant identity/calibration header from the build environment's
// -D PLANT_* flag (set per environment in platformio.ini). Each plant's saved,
// version-controlled config lives in include/plants/.

#if defined(PLANT_PHILODENDRON)
  #include "plants/philodendron.h"
#elif defined(PLANT_BOSTON_FERN)
  #include "plants/boston_fern.h"
#else
  #error "No plant selected. Build a plant environment, e.g.: pio run -e philodendron"
#endif
