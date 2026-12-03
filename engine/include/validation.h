#ifndef VALIDATION_H
#define VALIDATION_H

#include "disk_types.h"

// Girdi geçerliyse SIM_OK, değilse SIM_ERR_INPUT döner.
SimStatus validate_config(const DiskConfig *cfg);

#endif
