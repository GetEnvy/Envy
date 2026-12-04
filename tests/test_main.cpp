//
// test_main.cpp
//
// Test runner for Envy unit tests
// Structured output for CI integration
//
// This file is part of Envy (getenvy.com) (C) 2016-2026
// License: GNU Affero General Public License v3.0 (AGPLv3)
//

#include "test_framework.h"

#include <algorithm>
#include <cstring>

/// Run every self-registered unit-test module and return a nonzero exit code if any test fails.
int main(int argc, char** argv)
{
	(void)argc;
	(void)argv;

	// Registration order follows static initialization, which depends on link
	// order; sorting by name keeps runs comparable between builds.
	std::vector<TestModule> modules = test_module_registry();
	std::sort(modules.begin(), modules.end(),
	          [](const TestModule& a, const TestModule& b)
	          { return std::strcmp(a.name, b.name) < 0; });

	for (std::size_t i = 1; i < modules.size(); ++i)
	{
		if (std::strcmp(modules[i - 1].name, modules[i].name) == 0)
		{
			std::cout << "Test module registered more than once: " << modules[i].name << "\n";
			return 1;
		}
	}

#ifdef ENVY_TESTS_REQUIRE_MODULES_DIR
	// EnvyTests compiles tests/modules/*.cpp through a wildcard item. This
	// module lives there, so its absence means the wildcard matched nothing.
	const bool bWildcardModule = std::any_of(modules.begin(), modules.end(), [](const TestModule& registered)
	                                         { return std::strcmp(registered.name, "register_module_registry_smoke_tests") == 0; });
	if (!bWildcardModule)
	{
		std::cout << "tests/modules/*.cpp was not compiled into EnvyTests (register_module_registry_smoke_tests missing)\n";
		return 1;
	}
#endif

	TestSuite suite;
	for (const TestModule& registered : modules)
		registered.entry(suite);

	int failures = suite.run_all_tests();

	return (failures == 0) ? 0 : 1;
}
