# Testing

Tests use GoogleTest and temporary directories only.

```powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Tests cover empty/missing paths, nested directories, sorting, filtering,
cancellation, executable heuristics, unknown types, and misleading names.
