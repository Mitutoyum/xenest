#pragma once

#include <string_view>
#include <string>
#include <vector>

#include "client/memory/remote_object.h"

namespace Executor::Roblox {
	class PropertyDescriptor;

	class Instance : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		std::string Name() const;
		std::string FullName() const;
		std::string ClassName() const;

		Instance Parent() const;

		std::vector<Instance> GetChildren() const;
		std::vector<Instance> GetDescendants() const;

		PropertyDescriptor GetProperty(const std::string_view name) const;
		std::vector<PropertyDescriptor> GetProperties() const;

		Instance FindFirstChild(const std::string_view name) const;
		Instance FindFirstDescendant(const std::string_view name) const;

		Instance FindFirstChildOfClass(const std::string_view classname) const;
		Instance FindFirstChildWhichIsA(const std::string_view classname) const;

		bool IsA(const std::string_view classname) const;
	};
}