#pragma once

namespace Executor::Luau {
    enum LuaType {
        LUA_TNIL = 0,
        LUA_TBOOLEAN = 1,

        LUA_TLIGHTUSERDATA,
        LUA_TNUMBER,

    // #if LUA_VECTOR_DOUBLE == 0
        LUA_TVECTOR,
    // #endif

        LUA_TSTRING,

        LUA_TTABLE,
        LUA_TFUNCTION,
        LUA_TUSERDATA,
        LUA_TTHREAD,
        LUA_TBUFFER,
        LUA_TCLASS,
        LUA_TOBJECT,

    // #if LUA_VECTOR_DOUBLE == 1
    //     LUA_TVECTOR,
    // #endif

        LUA_TDEADKEY,
        LUA_TPROTO,
        LUA_TUPVAL,
        LUA_T_ALL,
        LUA_T_COUNT = LUA_TDEADKEY
    };
}