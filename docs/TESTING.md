# Testing

Tests use GoogleTest and temporary directories only.

```powershell
cmake -S . -B build-qt -G Ninja `
  -DCMAKE_CXX_COMPILER=E:\Qt\Tools\Tools\mingw1310_64\bin\g++.exe `
  -DCMAKE_PREFIX_PATH=E:\Qt\6.10.3\mingw_64 `
  -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=E:\Year4\100_possible_thing\Komnor_Somram\build\_deps\googletest-src `
  -DDISKGUARD_BUILD_QT=ON -DBUILD_TESTING=ON
cmake --build build-qt
ctest --test-dir build-qt --output-on-failure
```

Tests cover empty/missing paths, nested directories, sorting, filtering,
cancellation, file-type detection, heuristic assessments, misleading names,
and CSV/JSON escaping.
