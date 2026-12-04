# Envy unit tests

`EnvyTests` (`tests/EnvyTests.vcxproj`) is the Windows unit-test binary built
with the solution. Canonical commands and the Linux verification limits are in
[`docs/10_dev/cloud-agent-linux.md`](../docs/10_dev/cloud-agent-linux.md).

## Adding a test module

Modules register themselves, so a new module edits neither
`tests/test_main.cpp` nor `tests/EnvyTests.vcxproj`:

1. Create `tests/modules/test_<area>.cpp`. EnvyTests compiles every
   `tests/modules/*.cpp` through a wildcard item. Add the file on disk, not
   through the Visual Studio IDE, which may expand the wildcard into explicit
   items. Use a file name no other EnvyTests source uses: all objects share
   one intermediate directory.
2. Include `"../test_framework.h"`, define the entry point and register it
   right after its definition:

   ```cpp
   void register_area_tests(TestSuite& suite)
   {
       suite.add_test("Area: behavior under test", test_behavior);
   }

   ENVY_REGISTER_TEST_MODULE(register_area_tests);
   ```

`test_main.cpp` runs every registered module in name order.
`tests/check_test_registration.py` runs before EnvyTests compiles. It fails
the build when an entry point is never registered, a registration has no
entry point, a module is registered twice, `test_main.cpp` calls a module
directly, or two sources would share an object file name. A module that
needs per-file compiler settings (extra include directories or defines) stays
in `tests/` with its own explicit `<ClCompile>` entry in `EnvyTests.vcxproj`,
not in `tests/modules/`, and is registered the same way.

Existing modules in `tests/` keep their explicit `<ClCompile>` entries;
moving them is not required.
