//tparameters.h

#include <port.h>
#include "config/defines.h"
#include "hal.h"
#include "tparameters.h"

TParametersContainer Parameters;

static TDevice_Parameters						deviceParemeters;

void initParameters(void)
{                    
	Parameters.set(0, &deviceParemeters, 0);
}


