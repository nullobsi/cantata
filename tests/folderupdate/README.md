# Folder update integration test

Use a dedicated build directory. This configuration replaces the application
entry point with Qt Test and exercises the real tree, model and context menu
using synthetic MPD replies. It does not require a running MPD server.

From the source root with CMake 3.19 or newer and Qt 6 Test installed, run

```sh
cmake -S . -B build-folder-test -DCMAKE_PROJECT_Cantata_INCLUDE="$PWD/tests/folderupdate/test.cmake" -DNO_MSYS2_BUNDLEDLLS=ON
cmake --build build-folder-test
ctest --test-dir build-folder-test --output-on-failure
```
