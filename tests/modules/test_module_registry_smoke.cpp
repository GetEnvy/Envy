//
// test_module_registry_smoke.cpp
//
// Checks for the self-registering EnvyTests module registry. This module
// lives in tests/modules/, which EnvyTests compiles through a wildcard
// item, so test_main.cpp also uses its presence to prove that the wildcard
// still matches.
//
// This file is part of Envy (getenvy.com) (C) 2016-2026
// SPDX-License-Identifier: AGPL-3.0-or-later
//

#include "../test_framework.h"

#include <cstring>

static bool registry_contains(const char* name)
{
	for (const TestModule& registered : test_module_registry())
	{
		if (std::strcmp(registered.name, name) == 0)
			return true;
	}
	return false;
}

/// The wildcard-compiled module registered itself during static initialization.
static bool test_registry_contains_wildcard_module()
{
	return registry_contains("register_module_registry_smoke_tests");
}

/// Modules compiled outside tests/modules/ register the same way.
static bool test_registry_contains_other_modules()
{
	for (const TestModule& registered : test_module_registry())
	{
		if (std::strcmp(registered.name, "register_module_registry_smoke_tests") != 0)
			return true;
	}
	return false;
}

/// Every registration has a name and an entry point, and no name repeats.
static bool test_registry_entries_unique_and_complete()
{
	const std::vector<TestModule>& modules = test_module_registry();
	for (std::size_t i = 0; i < modules.size(); ++i)
	{
		if (modules[i].name == nullptr || modules[i].entry == nullptr)
			return false;
		for (std::size_t j = i + 1; j < modules.size(); ++j)
		{
			if (std::strcmp(modules[i].name, modules[j].name) == 0)
				return false;
		}
	}
	return !modules.empty();
}

void register_module_registry_smoke_tests(TestSuite& suite)
{
	suite.add_test("Test module registry: contains the tests/modules wildcard module",
	               test_registry_contains_wildcard_module);
	suite.add_test("Test module registry: contains modules from outside tests/modules", test_registry_contains_other_modules);
	suite.add_test("Test module registry: entries are complete and unique", test_registry_entries_unique_and_complete);
}

ENVY_REGISTER_TEST_MODULE(register_module_registry_smoke_tests);
