#pragma once

#include <cstdint>

namespace Executor {
    namespace Offsets {
        namespace FakeDataModel {
            inline constexpr uintptr_t Pointer = 0x940D470;
            inline constexpr uintptr_t RealDataModel = 0x1f8;
        }

        namespace DataModel {
            inline constexpr uintptr_t GameLoaded = 0x5e8;
        }

        namespace Instance {
            inline constexpr uintptr_t Children = 0x70;
            inline constexpr uintptr_t ClassDescriptor = 0x18;
            inline constexpr uintptr_t ClassName = 0x8;
            inline constexpr uintptr_t Name = 0x0;
            inline constexpr uintptr_t NameContainer = 0x68;
            inline constexpr uintptr_t Parent = 0x60;
        }

        namespace BaseScript {
            inline constexpr uintptr_t ThreadNode = 336;
        }

        namespace LocalScript {
            inline constexpr uintptr_t Embedded = 0x178;
        }

        namespace ModuleScript {
            inline constexpr uintptr_t Embedded = 0x120;
            inline constexpr uintptr_t BitFlags = 304;
            inline constexpr uintptr_t PerVMState = 312;
        }

        namespace PerVMState {
            inline constexpr uintptr_t Node = 8;
        }

        namespace ProtectedString {
            inline constexpr uintptr_t String = 0x18;
            inline constexpr uintptr_t Size = 0x28;
        }

        namespace ValueBase {
            inline constexpr uintptr_t Value = 0xa0;
        }

        namespace Descriptor {
            inline constexpr uintptr_t Name = 0x8;
        }

        namespace ClassDescriptor {
            inline constexpr uintptr_t Base = 0x1b8;

            inline constexpr uintptr_t PropertyDescriptors = 528;
            inline constexpr uintptr_t Mask = 8;
            inline constexpr uintptr_t Shift = 12;
            inline constexpr uintptr_t Control = 24;
            inline constexpr uintptr_t Nodes = 32;
        }

        namespace PropertyDescriptor {
            inline constexpr uintptr_t Flags = 180;
            inline constexpr uintptr_t ScriptableMask = 0x10;            
        }

        namespace Functions {
            inline constexpr uintptr_t PushInstance = 0x1FFD560;
        }

        namespace Constants {
            inline constexpr uintptr_t InstanceTag = 0x9389124;
        }

        namespace ScriptContext {
            inline constexpr uintptr_t RequireBypass = 2904;

            inline constexpr uintptr_t Facet = 2728;
            inline constexpr uintptr_t LoadedModules = 136;

            inline constexpr uintptr_t GlobalStates = 416;
            inline constexpr uintptr_t VMStateSize = 800;
            inline constexpr uintptr_t VMStateToState = 384;
            inline constexpr uintptr_t StateToAsRaw = 280;
        }

        namespace LuaState {
            inline constexpr uintptr_t Global = 32;
            inline constexpr uintptr_t UserData = 16;
            inline constexpr uintptr_t Namecall = 104;
            inline constexpr uintptr_t GT = 112;
            inline constexpr uintptr_t Top = 24;

            inline constexpr uintptr_t CI = 64;
            inline constexpr uintptr_t BaseCI = 128;
        }

        namespace GlobalState {
            inline constexpr uintptr_t GCThresold = 0;
            inline constexpr uintptr_t CurrentWhite = 18;
            inline constexpr uintptr_t GCState = 17;
            inline constexpr uintptr_t PtrEncActive = 21704;
            inline constexpr uintptr_t MT = 824;
            inline constexpr uintptr_t AllGCOPages = 440;
            inline constexpr uintptr_t Registry = 1568;
            inline constexpr uintptr_t MainThread = 488;
        }

        struct CommonHeader {
            uint8_t TypeTag;
            uint8_t MemCat;
            uint8_t Marked;
        };

        struct LuaPage {
            uint8_t _pad0[0x8];
            uintptr_t ListNext;
            uint8_t   _pad1[0x10];
            int PageSize;
            int  BlockSize;
            uint8_t   _pad2[0x8];
            int FreeNext;
            int  BusyBlocks;
            uint8_t   _pad3[0x8];
            char Data[1];
        };

        namespace CallInfo {
            inline constexpr uintptr_t Func = 8;
            inline constexpr uintptr_t Base = 0;
            inline constexpr uintptr_t Top = 16;
        }
        
        namespace UpVal {
            inline constexpr uintptr_t V = 8;
        }

        namespace ExtraSpace {
            inline constexpr uintptr_t Identity = 88;
            inline constexpr uintptr_t Capabilities = 128;
            inline constexpr uintptr_t Source = 144;
        }

        namespace Proto {
            inline constexpr uintptr_t K = 72;
            inline constexpr uintptr_t SizeK = 164;
            inline constexpr uintptr_t P = 24;
            inline constexpr uintptr_t SizeP = 180;
            inline constexpr uintptr_t Code = 80;
            inline constexpr uintptr_t SizeCode = 176;
            // inline constexpr uintptr_t DebugName = 24;

            inline constexpr uintptr_t IsVarArg = 3;
            inline constexpr uintptr_t NumParams = 7;
            inline constexpr uintptr_t MaxStackSize = 4;
        }

        namespace LuaTable {
            inline constexpr uintptr_t SafeEnv = 3;
            inline constexpr uintptr_t ReadOnly = 6;
            inline constexpr uintptr_t LSizeNode = 4;
            inline constexpr uintptr_t SizeArray = 8;
            inline constexpr uintptr_t Metatable = 16;
            inline constexpr uintptr_t Node = 32;
            inline constexpr uintptr_t Array = 40;
        }

        namespace Closure {
            inline constexpr uintptr_t IsC = 5;
            inline constexpr uintptr_t Env = 16;
            inline constexpr uintptr_t P = 24;
            inline constexpr uintptr_t F = 40;
            // inline constexpr uintptr_t DebugName = 24;

            inline constexpr uintptr_t NUpvalues = 6;
            inline constexpr uintptr_t Upvals = 48;
            inline constexpr uintptr_t Uprefs = 32;

            inline constexpr uintptr_t StackSize = 3;
        }

        namespace FFlagDataBank {
            inline constexpr uintptr_t Pointer = 0x8B039D8;
        }

        namespace ValueGetSet {
            inline constexpr uintptr_t FastVarType = 16;
            inline constexpr uintptr_t FastVarValueType = 20;
            inline constexpr uintptr_t Value = 32;
        }

        namespace Node {
            inline constexpr uintptr_t WeakThreadRef = 16;
        }

        namespace WeakThreadRef {
            inline constexpr uintptr_t LiveLuaRef = 24;
        }

        namespace LiveLuaRef {
            inline constexpr uintptr_t LuaState = 40;
            inline constexpr uintptr_t ObjectId = 76;
        }

        namespace TString {
            inline constexpr uintptr_t Len = 20;
            inline constexpr uintptr_t Data = 24;
        }

        namespace LuaNode {
            inline constexpr uintptr_t Value = 0x0;
            inline constexpr uintptr_t Key = 0x10;
        }

        namespace LuauObject {
            inline constexpr uintptr_t LClass = 16;
        }

        namespace LuauClass {
            inline constexpr uintptr_t InstanceMetatable = 80;
        }

        namespace LuauBuffer {
            inline constexpr uintptr_t Len = 0x4;
            inline constexpr uintptr_t Data = 0x8;
        }

        namespace TKey {
            inline constexpr uintptr_t Value = 0x0;
            inline constexpr uintptr_t Packed = 0xc;
        }

        namespace TValue {
            inline constexpr uintptr_t Value = 0x0;
            inline constexpr uintptr_t Extra = 0x8;
            inline constexpr uintptr_t TypeTag = 0xC;
        }

        namespace Udata {
            inline constexpr uintptr_t Tag = 0x3;
            inline constexpr uintptr_t Len = 0x4;
            inline constexpr uintptr_t Metatable = 0x8;
            inline constexpr uintptr_t Data = 0x10;
        }
    }
}