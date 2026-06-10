/*
    Ipbufscan scripting subsystem
*/
#ifndef SCRIPTING_H
#define SCRIPTING_H
#include "proto-banner1.h"
struct Ipbufscan;

extern const struct ProtocolParserStream banner_scripting;

/**
 * Load the Lua scripting library and run the initialization
 * stage of all the specified scripts
 */
void scripting_init(struct Ipbufscan *ipbufscan);

/**
 * Create the "Ipbufscan" object within the scripting subsystem
 */
void scripting_ipbufscan_init(struct Ipbufscan *ipbufscan);

#endif

