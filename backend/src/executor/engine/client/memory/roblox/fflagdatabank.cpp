// #include <unordered_set>

// #include "update/offsets.h"
// #include "fflagdatabank.h"

// namespace Executor::Roblox {
//     FFlagDataBank::FFlag::FFlag(const std::string& name, uintptr_t address, bool is_registered, const Process* process) : _name(name), _address(address), _is_registered(is_registered), _process(process) {}

//     uintptr_t FFlagDataBank::FFlag::Self() const {
//         return _address;
//     }

//     bool FFlagDataBank::FFlag::IsRegistered() const {
//         return _is_registered;
//     }

//     void FFlagDataBank::Initialize() {
//         _cached_fflags.clear();

//         uintptr_t buckets_pointer = ReadFrom<uintptr_t>(0x18);
//         uintptr_t bucket_mask = ReadFrom<uintptr_t>(0x30);
//         uint64_t bucket_count = bucket_mask + 1;

//         std::unordered_set<uintptr_t> visited_nodes;

//         for (uint64_t bucket_index = 0; bucket_index < bucket_count; bucket_index++) {
//             uintptr_t bucket_offset = buckets_pointer + (bucket_index * 0x10);
//             uintptr_t first_node = _process->Read<uintptr_t>(bucket_offset);
//             uintptr_t last_node = _process->Read<uintptr_t>(bucket_offset + 0x8);

//             if (!first_node || first_node == last_node) {
//                 continue;
//             }

//             uintptr_t current_node = first_node;

//             while (current_node && current_node != last_node) {
//                 if (visited_nodes.count(current_node))
//                     break;

//                 visited_nodes.insert(current_node);

//                 std::string fflag_name = "";

//                 try {
//                     fflag_name = _process->Read<std::string>(current_node + 0x10);
//                 }
//                 catch (...) {}

//                 if (!fflag_name.empty()) {
//                     uintptr_t valuegetset = _process->Read<uintptr_t>(current_node + Offsets::FFlagDataBank::ValueGetSet);
//                     uintptr_t value = _process->Read<uintptr_t>(valuegetset + Offsets::FFlagDataBank::ValueGetSetToValue);
//                     bool is_registered = true;

//                     uintptr_t vtable = _process->Read<uintptr_t>(valuegetset);
//                     std::string rtti_name = _process->ReadRTTI(vtable);

//                     if (rtti_name == ".?AVUnregisteredValueGetSet@FLog@@") {
//                         is_registered = false;
//                     }

//                     _cached_fflags.emplace(fflag_name, FFlag(fflag_name, value, is_registered, _process));
//                 }

//                 uintptr_t next_node = _process->Read<uintptr_t>(current_node + 0x8);
//                 if (!next_node || next_node == first_node) break;
//                 current_node = next_node;
//             }
//         }

//         _is_cached = true;
//     }

//     std::expected<FFlagDataBank::FFlag, std::string> FFlagDataBank::GetFFlag(const std::string_view name) const {
//         if (!_is_cached)
//             Initialize();

//         auto it = _cached_fflags.find(std::string(name));
//         if (it != _cached_fflags.end()) {
//             return it->second;
//         }

//         return std::unexpected(std::string(name) + " fflag not found");
//     }

//     const std::unordered_map<std::string, FFlagDataBank::FFlag>& FFlagDataBank::GetAllFFlags() const {
//         if (!_is_cached) {
//             Initialize();
//         }

//         return _cached_fflags;
//     }
// }

#include "fflagdatabank.h"
#include "valuegetset.h"

#include "client/memory/offsets.h"

namespace Executor::Roblox {
    FFlagDataBank FFlagDataBank::Get(const Process& process) {
        uintptr_t fflagdatabank = process.Read<uintptr_t>(process.GetBaseAddress() + Offsets::FFlagDataBank::Pointer);

        if (!fflagdatabank) return FFlagDataBank();

        return FFlagDataBank(fflagdatabank, &process);
    }

    ValueGetSet FFlagDataBank::FindFFlag(std::string_view name) const {
        uint64_t hash = 0xCBF29CE484222325;
        for (unsigned char c : name)
            hash = (hash ^ c) * 0x100000001B3;

        uintptr_t vec = ReadFrom<uintptr_t>(0x18);

        uint64_t mask = ReadFrom<uint64_t>(0x30);
        uint64_t bucket = hash & mask;

        uintptr_t node = process->Read<uintptr_t>(vec + bucket * 0x10);

        if (!node) return ValueGetSet();

        std::string fflag_name;

        try {
            fflag_name = process->Read<std::string>(node + 0x10);
        }
        catch (...) {}

        if (fflag_name != name) return ValueGetSet();

        uintptr_t valuegetset = process->Read<uintptr_t>(node + 0x30);

        if (!valuegetset) return ValueGetSet();

        return ValueGetSet(valuegetset, process);
    }
}