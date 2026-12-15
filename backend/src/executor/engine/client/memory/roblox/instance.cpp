#include "instance.h"
#include "propertydescriptor.h"

#include "services/logger.h"

#include "client/memory/offsets.h"

#include <ranges>

namespace Executor::Roblox {
	std::string Instance::Name() const {
		uintptr_t name_container = ReadFrom<uintptr_t>(Offsets::Instance::NameContainer);
		uintptr_t name_ptr = name_container + Offsets::Instance::Name;

		std::string name = "";

		try {
			name = process->Read<std::string>(name_ptr);
		}
		catch (...) {}

		return name;
	}

	std::string Instance::FullName() const {
		std::vector<std::string> names;

		Instance current = *this;

		while (current.IsValid()) {
			names.push_back(current.Name());
			current = current.Parent();
		}

		std::string full_name = "game";

		for (auto it = names.rbegin(); it != names.rend(); ++it) {
			if (*it == "Ugc")
				continue;

			full_name += "." + *it;
		}

		return full_name;
	}

	std::string Instance::ClassName() const {
		uintptr_t classdescriptor = ReadFrom<uintptr_t>(Offsets::Instance::ClassDescriptor);
		uintptr_t classname_ptr = process->Read<uintptr_t>(classdescriptor + Offsets::Instance::ClassName);

		if (!classname_ptr) {
			return "";
		}

		std::string classname = "";

		try {
			classname = process->Read<std::string>(classname_ptr);
		}
		catch (...) {}

		return classname;
	}

	Instance Instance::Parent() const {
		uintptr_t parent = ReadFrom<uintptr_t>(Offsets::Instance::Parent);
		return Instance(parent, process);
	}

	std::vector<Instance> Instance::GetChildren() const {
		std::vector<Instance> children;

		uintptr_t children_ptr = ReadFrom<uintptr_t>(Offsets::Instance::Children);

		if (!children_ptr)
			return children;

		uintptr_t start = process->Read<uintptr_t>(children_ptr);
		uintptr_t end = process->Read<uintptr_t>(children_ptr + 0x8);

		if (!start || start == end)
			return children;

		for (; start < end; start += 0x10) {
			uintptr_t child = process->Read<uintptr_t>(start);
			if (child) {
				children.emplace_back(child, process);
			}
		}

		return children;
	}

	Instance Instance::FindFirstChild(const std::string_view name) const {
		if (!IsValid())
			return Instance();

		for (const auto& child : GetChildren()) {
			if (child.Name() == name)
				return child;

		}

		return Instance();
	}

	Instance Instance::FindFirstDescendant(const std::string_view name) const {
		if (!IsValid())
			return Instance();

		for (const auto& child : GetDescendants()) {
			if (child.Name() == name)
				return child;
		}

		return Instance();
	}

	Instance Instance::FindFirstChildOfClass(const std::string_view classname) const {
		if (!IsValid())
			return Instance();

		for (const auto& child : GetChildren()) {
			if (child.ClassName() == classname)
				return child;
		}

		return Instance();
	}

	Instance Instance::FindFirstChildWhichIsA(const std::string_view classname) const {
		if (!IsValid())
			return Instance();

		for (const auto& child : GetChildren()) {
			if (child.IsA(classname))
				return child;
		}

		return Instance();
	}

	bool Instance::IsA(const std::string_view classname) const {
		uintptr_t classdescriptor = ReadFrom<uintptr_t>(Offsets::Instance::ClassDescriptor);

		while (true) {
			if (!classdescriptor) break;

			uintptr_t base_classname_ptr = process->Read<uintptr_t>(classdescriptor + Offsets::Instance::ClassName);

			if (!base_classname_ptr) break;

			try {
				std::string base_classname = process->Read<std::string>(base_classname_ptr);

				if (base_classname == classname)
					return true;

				if (base_classname == "<<<ROOT>>>")
					return false;
			}
			catch (...) {}

			classdescriptor = process->Read<uintptr_t>(classdescriptor + Offsets::ClassDescriptor::Base);
		}

		return false;
	}

	std::vector<Instance> Instance::GetDescendants() const {
		std::vector<Instance> descendants;

		for (const auto& child : GetChildren()) {
			std::vector<Instance> child_descendants = child.GetDescendants();

			descendants.push_back(child);
			descendants.insert(descendants.end(),
				std::make_move_iterator(child_descendants.begin()),
				std::make_move_iterator(child_descendants.end()));
		}

		return descendants;
	}

	PropertyDescriptor Instance::GetProperty(const std::string_view name) const {
		uintptr_t classdescriptor = ReadFrom<uintptr_t>(Offsets::Instance::ClassDescriptor);
		uintptr_t propertydescriptors = classdescriptor + Offsets::ClassDescriptor::PropertyDescriptors;

		uint32_t mask = process->Read<uint32_t>(propertydescriptors + Offsets::ClassDescriptor::Mask);
		uint32_t shift = process->Read<uint32_t>(propertydescriptors + Offsets::ClassDescriptor::Shift);

		uintptr_t control = process->Read<uintptr_t>(propertydescriptors + Offsets::ClassDescriptor::Control);
		uintptr_t nodes = process->Read<uintptr_t>(propertydescriptors + Offsets::ClassDescriptor::Nodes);

		if (!control || !nodes || shift < 4 || shift >= 32)
			return PropertyDescriptor();

		uint64_t hash = 0;

		for (unsigned char c : name) {
			hash ^= (hash << 6) + (hash >> 2) + 2654435769ULL + c;
		}

		uint32_t mixed = static_cast<uint32_t>(
			0x9E3779B1ULL * hash
		);

		uint32_t index = mixed >> (32 - shift);
		uint32_t fingerprint = mixed << shift;

		uint32_t group = index & 0xFFFFFFF0;

		while (true) {
			for (uint32_t i = 0; i < 16; ++i) {
				uint32_t slot = group + ((index + static_cast<uint32_t>(0x4D72EB980136AF5CULL >> (4 * i))) & 0xF);

				uint32_t entry = process->Read<uint32_t>(control + slot * 4);

				if (entry == UINT32_MAX)
					return PropertyDescriptor();

				if (((fingerprint ^ entry) & ~mask) != 0)
					continue;

				PropertyDescriptor property(process->Read<uintptr_t>(nodes + 0x10 * (entry & mask)), process);

				if (!property.IsValid())
					continue;

				if (property.Name() != name)
					continue;

				return property;
			}

			group = (group + 16) & ((1u << shift) - 1);
		}
	}

	std::vector<PropertyDescriptor> Instance::GetProperties() const {
		std::vector<PropertyDescriptor> properties;

		uintptr_t classdescriptor = ReadFrom<uintptr_t>(Offsets::Instance::ClassDescriptor);
		uintptr_t propertydescriptors = classdescriptor + Offsets::ClassDescriptor::PropertyDescriptors;

		uint32_t mask = process->Read<uint32_t>(propertydescriptors + Offsets::ClassDescriptor::Mask);
		uint32_t shift = process->Read<uint32_t>(propertydescriptors + Offsets::ClassDescriptor::Shift);

		uintptr_t control = process->Read<uintptr_t>(propertydescriptors + Offsets::ClassDescriptor::Control);
		uintptr_t nodes = process->Read<uintptr_t>(propertydescriptors + Offsets::ClassDescriptor::Nodes);

		if (!control || !nodes || shift < 4 || shift >= 32)
			return properties;

		for (uint32_t i = 0; i <= mask; ++i) {
			uint32_t entry = process->Read<uint32_t>(control + i * 4);

			if (entry == UINT32_MAX)
				continue;

			PropertyDescriptor property(process->Read<uintptr_t>(nodes + 0x10 * (entry & mask)), process);

			if (!property.IsValid())
				continue;

			properties.push_back(property);
		}

		return properties;
	}
}