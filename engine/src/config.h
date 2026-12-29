// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// Library configuration: preprocessor definitions only, for the C sources
// and for the assembly ones (.S)
//─────────────────────────────────────────────────────────────────────────────
#pragma once

// Boolean values
#define TRUE						(1)		// Value for "TRUE" boolean
#define FALSE						(0)		// Value for "FALSE" boolean

#include "config_option.h"		// Configuration options
#include "msxgl_config.h"		// Application configuration (must exist in the project folder)
#include "config_default.h"		// Default configuration
#include "config_validate.h"	// Configuration parameters validation
