#include "ipbufscan.h"
#include "scripting.h"
#include "stub-lua.h"
#include "unusedparm.h"

#define IPBUFSCAN_CLASS "IPBufScan Class"

struct IpbufscanWrapper
{
    struct Ipbufscan *ipbufscan;
};

/***************************************************************************
 * "setconfig" function in Lua.
 *
 * Called to set a generic name=value parameter. Any configuration
 * option that can be set on the command-line, or from within a config
 * file, can be set via this function.
 ***************************************************************************/
static int mass_setconfig(struct lua_State *L)
{
    struct IpbufscanWrapper *wrapper;
    struct Ipbufscan *ipbufscan;
    const char *name;
    const char *value;
    
    wrapper = luaL_checkudata(L, 1, IPBUFSCAN_CLASS);
    ipbufscan = wrapper->ipbufscan;
    name = luaL_checkstring(L, 2);
    value = luaL_checkstring(L, 3);
    
    ipbufscan_set_parameter(ipbufscan, name, value);
    
    return 0;
}

/***************************************************************************
 ***************************************************************************/
static int mass_gc(struct lua_State *L)
{
    //struct IpbufscanWrapper *wrapper;
    //struct Ipbufscan *ipbufscan;

    UNUSEDPARM(L);

    //wrapper = luaL_checkudata(L, 1, IPBUFSCAN_CLASS);
    //ipbufscan = wrapper->ipbufscan;

    /* I'm hot sure what I should do here for shutting down this object,
     * but I'm registering a garbage collection function anyway */
    
    return 0;
}


/***************************************************************************
 * This function creases the object called "Ipbufscan" in the global
 * variable space of a Lua script. The script can then interact
 * with this object in order to setup the scan that it wants to
 * do.
 ***************************************************************************/
void scripting_ipbufscan_init(struct Ipbufscan *ipbufscan)
{
    struct IpbufscanWrapper *wrapper;
    struct lua_State *L = ipbufscan->scripting.L;

    static const luaL_Reg my_methods[] = {
        {"setconfig",   mass_setconfig},
        {"__gc",        mass_gc},
        {NULL, NULL}
    };

    /*
     * Lua: Create a class to wrap a 'socket'
     */
    
    luaL_newmetatable(L, IPBUFSCAN_CLASS);
    lua_pushvalue(L, -1);
    lua_setfield(L, -2, "__index");
    luaL_setfuncs(L, my_methods, 0);
    lua_pop(L, 1);
    
    /* Lua: create a  wrapper object and push it onto the stack */
    wrapper = lua_newuserdata(L, sizeof(*wrapper));
    memset(wrapper, 0, sizeof(*wrapper));
    wrapper->ipbufscan = ipbufscan;
    
    /* Lua: set the class/type */
    luaL_setmetatable(L, IPBUFSCAN_CLASS);
    
    lua_setglobal(L, "IPBufScan");
    
}
