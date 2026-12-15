find_package(OpenSSL REQUIRED)
find_package(msgpack-cxx REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(httplib CONFIG REQUIRED)
find_package(unofficial-luau CONFIG REQUIRED)

add_subdirectory(bytecoder)

add_executable(build_initscript tools/build_initscript.cpp)
target_compile_features(build_initscript PRIVATE cxx_std_23)
set_target_properties(build_initscript PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(build_initscript PRIVATE Bytecoder)
include(cmake/BuildInitScript.cmake)

add_library(Backend SHARED
    "${INITSCRIPT_HEADER}"

    src/executor/executor.cpp

    src/executor/engine/engine.cpp
    src/executor/engine/services/paths.cpp
    src/executor/engine/services/logger.cpp
    src/executor/engine/services/settings.cpp
    src/executor/engine/services/client_manager.cpp

    src/executor/engine/client/client.cpp
    src/executor/engine/client/process.cpp
    src/executor/engine/client/hook_registry.cpp
    src/executor/engine/client/teleport_queue.cpp
    src/executor/engine/client/teleport_handler.cpp
    
    src/executor/engine/client/common/cryptography.cpp
    src/executor/engine/client/common/string.cpp
    src/executor/engine/client/common/identity.cpp
    src/executor/engine/client/common/file.cpp
    src/executor/engine/client/common/msgpack.cpp

    src/executor/engine/client/memory/remote_object.cpp
    src/executor/engine/client/memory/luau/callinfo.cpp
    src/executor/engine/client/memory/luau/closure.cpp
    src/executor/engine/client/memory/luau/extraspace.cpp
    src/executor/engine/client/memory/luau/globalstate.cpp
    src/executor/engine/client/memory/luau/luanode.cpp
    src/executor/engine/client/memory/luau/luapage.cpp
    src/executor/engine/client/memory/luau/luastate.cpp
    src/executor/engine/client/memory/luau/luatable.cpp
    src/executor/engine/client/memory/luau/luaubuffer.cpp
    src/executor/engine/client/memory/luau/luauclass.cpp
    src/executor/engine/client/memory/luau/luauobject.cpp
    src/executor/engine/client/memory/luau/proto.cpp
    src/executor/engine/client/memory/luau/tkey.cpp
    src/executor/engine/client/memory/luau/tstring.cpp
    src/executor/engine/client/memory/luau/tvalue.cpp
    src/executor/engine/client/memory/luau/udata.cpp
    src/executor/engine/client/memory/luau/upval.cpp

    src/executor/engine/client/memory/roblox/datamodel.cpp
    src/executor/engine/client/memory/roblox/descriptor.cpp
    src/executor/engine/client/memory/roblox/fflagdatabank.cpp
    src/executor/engine/client/memory/roblox/valuegetset.cpp
    src/executor/engine/client/memory/roblox/instance.cpp
    src/executor/engine/client/memory/roblox/localscript.cpp
    src/executor/engine/client/memory/roblox/modulescript.cpp
    src/executor/engine/client/memory/roblox/objectvalue.cpp
    src/executor/engine/client/memory/roblox/propertydescriptor.cpp
    src/executor/engine/client/memory/roblox/scriptcontext.cpp
    src/executor/engine/client/memory/roblox/stringvalue.cpp
    src/executor/engine/client/memory/roblox/taskscheduler.cpp
    src/executor/engine/client/memory/roblox/luasourcecontainer.cpp

    src/executor/engine/client/bridge/bridge.cpp
    src/executor/engine/client/bridge/stream.cpp
    src/executor/engine/client/bridge/message.cpp
    src/executor/engine/client/bridge/thread_pool.cpp

    src/executor/engine/client/bridge/listeners/listener.cpp
    src/executor/engine/client/bridge/listeners/closure/closure.cpp
    src/executor/engine/client/bridge/listeners/closure/checkcaller.cpp
    src/executor/engine/client/bridge/listeners/closure/hookfunction.cpp
    src/executor/engine/client/bridge/listeners/closure/getfunctionhash.cpp
    src/executor/engine/client/bridge/listeners/closure/iscclosure.cpp
    src/executor/engine/client/bridge/listeners/closure/clonefunction.cpp
    src/executor/engine/client/bridge/listeners/closure/restorefunction.cpp
    src/executor/engine/client/bridge/listeners/closure/loadstring.cpp
    src/executor/engine/client/bridge/listeners/debug/debug.cpp
    src/executor/engine/client/bridge/listeners/debug/getconstant.cpp
    src/executor/engine/client/bridge/listeners/debug/getconstants.cpp
    src/executor/engine/client/bridge/listeners/debug/getproto.cpp
    src/executor/engine/client/bridge/listeners/debug/getprotos.cpp
    src/executor/engine/client/bridge/listeners/debug/getstack.cpp
    src/executor/engine/client/bridge/listeners/debug/getupvalue.cpp
    src/executor/engine/client/bridge/listeners/debug/getupvalues.cpp
    src/executor/engine/client/bridge/listeners/debug/setconstant.cpp
    src/executor/engine/client/bridge/listeners/debug/setstack.cpp
    src/executor/engine/client/bridge/listeners/debug/setupvalue.cpp
    src/executor/engine/client/bridge/listeners/environment/environment.cpp
    src/executor/engine/client/bridge/listeners/environment/filtergc.cpp
    src/executor/engine/client/bridge/listeners/environment/getgc.cpp
    src/executor/engine/client/bridge/listeners/environment/getgenv.cpp
    src/executor/engine/client/bridge/listeners/environment/getreg.cpp
    src/executor/engine/client/bridge/listeners/environment/getrenv.cpp
    src/executor/engine/client/bridge/listeners/filesystem/filesystem.cpp
    src/executor/engine/client/bridge/listeners/filesystem/appendfile.cpp
    src/executor/engine/client/bridge/listeners/filesystem/delfile.cpp
    src/executor/engine/client/bridge/listeners/filesystem/delfolder.cpp
    # src/executor/engine/client/bridge/listeners/filesystem/getcustomasset.cpp
    src/executor/engine/client/bridge/listeners/filesystem/isfile.cpp
    src/executor/engine/client/bridge/listeners/filesystem/isfolder.cpp
    src/executor/engine/client/bridge/listeners/filesystem/listfiles.cpp
    # src/executor/engine/client/bridge/listeners/filesystem/loadfile.cpp
    src/executor/engine/client/bridge/listeners/filesystem/makefolder.cpp
    src/executor/engine/client/bridge/listeners/filesystem/readfile.cpp
    src/executor/engine/client/bridge/listeners/filesystem/writefile.cpp
    src/executor/engine/client/bridge/listeners/instance/instance.cpp
    src/executor/engine/client/bridge/listeners/instance/cloneref.cpp
    src/executor/engine/client/bridge/listeners/instance/compareinstances.cpp
    src/executor/engine/client/bridge/listeners/instance/getinstances.cpp
    src/executor/engine/client/bridge/listeners/metatable/metatable.cpp
    src/executor/engine/client/bridge/listeners/metatable/getnamecallmethod.cpp
    src/executor/engine/client/bridge/listeners/metatable/getrawmetatable.cpp
    src/executor/engine/client/bridge/listeners/metatable/isreadonly.cpp
    src/executor/engine/client/bridge/listeners/metatable/setrawmetatable.cpp
    src/executor/engine/client/bridge/listeners/metatable/setreadonly.cpp
    src/executor/engine/client/bridge/listeners/miscellaneous/miscellaneous.cpp
    src/executor/engine/client/bridge/listeners/miscellaneous/queue_on_teleport.cpp
    src/executor/engine/client/bridge/listeners/miscellaneous/request.cpp
    src/executor/engine/client/bridge/listeners/reflection/reflection.cpp
    src/executor/engine/client/bridge/listeners/reflection/getthreadidentity.cpp
    src/executor/engine/client/bridge/listeners/reflection/setthreadidentity.cpp
    src/executor/engine/client/bridge/listeners/reflection/isscriptable.cpp
    src/executor/engine/client/bridge/listeners/reflection/setscriptable.cpp
    src/executor/engine/client/bridge/listeners/reflection/getfflag.cpp
    src/executor/engine/client/bridge/listeners/reflection/setfflag.cpp
    src/executor/engine/client/bridge/listeners/script/script.cpp
    src/executor/engine/client/bridge/listeners/script/getloadedmodules.cpp
    src/executor/engine/client/bridge/listeners/script/getrunningscripts.cpp
    src/executor/engine/client/bridge/listeners/script/getscriptbytecode.cpp
    src/executor/engine/client/bridge/listeners/script/getscriptclosure.cpp
    src/executor/engine/client/bridge/listeners/script/getscriptfromthread.cpp
    src/executor/engine/client/bridge/listeners/script/getscripthash.cpp
    src/executor/engine/client/bridge/listeners/script/getsenv.cpp

    src/executor/engine/client/bridge/listeners/sandbox_thread.cpp
    src/executor/engine/client/bridge/listeners/test.cpp
)

target_compile_features(Backend PUBLIC cxx_std_23)
set_target_properties(Backend PROPERTIES
    CXX_EXTENSIONS OFF
    OUTPUT_NAME "Executor"
)

target_include_directories(Backend
    PUBLIC
        include/
    PRIVATE
        src/
        resources/
        generated/
        src/executor/engine/
)

target_compile_definitions(Backend PRIVATE
    EXECUTOR_EXPORTS
    NOMINMAX
    CPPHTTPLIB_OPENSSL_SUPPORT
    MSGPACK_NO_BOOST
)

target_link_libraries(Backend PRIVATE
    Shared
    Bytecoder

    ntdll
    OpenSSL::SSL
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
    msgpack-cxx
    httplib::httplib
    unofficial::luau::Luau.VM
)