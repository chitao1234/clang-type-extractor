# Dependency Builder Fixtures

These headers are not automated tests; they are self-contained translation units
that stress the `TypeDependencyBuilder` in different ways. Run the extractor
against them (with `compile_commands.json` pointing at the fixtures directory)
and compare the results to the `*_expected` files to verify ordering, aliasing,
and forward-declaration behavior.

## Fixtures

- `c_complex.h` / `c_complex_expected.h`
  - Targets the `DeviceContext` type.
  - Mixes typedef aliases, arrays of structs, and pointer-only dependencies.
  - Expects the builder to emit forward declarations for `PacketSummary`,
    `PacketBuffer`, etc., and to order the typedefs ahead of their first use.

- `cpp_complex.hpp` / `cpp_complex_expected.hpp`
  - Targets `model::DriverFacade`.
  - Exercises namespace-scoped templates, nested aliases, and member references
    that require only incomplete types.
  - Useful for validating that template instantiations pull in the right helper
    definitions while keeping pointer-based dependencies forward-declared.

- `cpp_entangled.hpp` / `cpp_entangled_expected.hpp`
  - Targets `transport::engine::DriverHarness`.
  - Packs inline namespaces, alias templates, nested using-declarations, and
    type traits shared across multiple namespaces.
  - Highlights whether template alias headers and namespace-wrapping logic are
    emitted correctly when definitions live in inline namespaces.

- `cpp_mixed.hpp` / `cpp_mixed_expected.hpp`
  - Targets `orchestration::Coordinator`.
  - Mixes inline namespaces with nested alias templates and dependent member
    types (e.g., `typename Traits::Policy`).
  - Helps confirm we don't drop template parameters or namespace qualifiers
    when emitting using-aliases and that dependent types only trigger the
    necessary forward declarations.

To generate an expected header manually you can run something similar to:

```bash
cmake -S . -B build
cmake --build build
./build/clang-type-extractor \
  --type DeviceContext \
  --output - \
  fixtures/dependency_builder/c_complex.h --
```

Adjust the `--type` and input path for the C++ fixture to inspect its output.
