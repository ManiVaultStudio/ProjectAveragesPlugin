# ProjectAveragesPlugin

A ManiVault analysis plugin that maps a selected feature from a point dataset of cluster averages onto the points of the analysis input dataset. Cluster names are the join key between the average rows and the point clusters.

## Inputs and result

The plugin takes an input `Points` dataset (the points receiving mapped values) and asks you to select three related datasets: the averages `Points` dataset, a `Cluster` dataset labeling rows in that averages dataset, and a `Cluster` dataset labeling points in the input dataset. Choose a numeric dimension from the averages dataset; the plugin assigns each input point the value belonging to its matching cluster name and writes a one-dimensional derived `Points` dataset named for that feature.

Cluster indices in the averages cluster dataset must index the average rows, and names in the two cluster datasets must match. Values for points whose cluster name has no matching average are left at zero. Mapping can run manually or update automatically when the selected datasets or feature change. The output settings also provide CSV export; when the input has a `Sample Names` property it is used for the `cell_label` column, otherwise labels are written as `Unknown`.

## Follow the implementation

- [`src/ProjectAveragesPlugin.cpp`](src/ProjectAveragesPlugin.cpp): input validation, cluster-name mapping, output updates, and CSV export.
- [`src/SettingsAction.cpp`](src/SettingsAction.cpp): dataset/dimension selectors, auto-update, manual update, and export actions.
- [`src/ProjectAveragesPlugin.h`](src/ProjectAveragesPlugin.h): analysis plugin and state declarations.
- [`PluginInfo.json`](PluginInfo.json): plugin type and input dependency.
- [`CMakeLists.txt`](CMakeLists.txt): build dependencies and installation.

## Build

Build with CMake 3.22+ in a ManiVault development environment with Qt 6 Widgets and WebEngineWidgets, plus ManiVault Core, PointData, and ClusterData. The target requests C++20.

```powershell
cmake -S . -B build -DManiVault_INSTALL_DIR="C:/Path/To/ManiVault"
cmake --build build --config Release
```

## Build and test

This plugin is built from the source workspace with ManiVault Core and its declared Qt and data-plugin dependencies. Enable the workspace test option to build its GoogleTest suite and register it with CTest.

```powershell
cmake -S source -B build -DMV_BUILD_TESTING=ON
cmake --build build --config Release --target ProjectAveragesPlugin
ctest --test-dir build -R ProjectAveragesPluginStreamingApiGTest --output-on-failure
```

The streaming API contract test checks row-major view layout, row stride, and payload lifetime.

Run `cmake --build build --target lint_streaming_api` to check that requested plugin sources do not use legacy random-access point reads. The workspace `.clang-format` file defines the C++ formatting policy.

## License

This project is distributed under the GNU Lesser General Public License, version 3. See [LICENSE.txt](LICENSE.txt).
