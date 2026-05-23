# gmods

<p>
  <img src="assets/logo.svg" alt="gmods logo" width="96" height="96">
</p>

`gmods` is a small C++20 library for package/mod manifests, dependency
resolution, selection files, and catalog records. It is intended for vendored
game libraries and tools that need mod/content package policy without depending
on Gubsy.

The library uses strict S-expression files through `gsexp`.

`gmods` is not a scripting runtime, mod server, asset loader, menu system, or
sandbox. It decides package identity and order. `gassets` consumes the ordered
content roots.

## Target

- `gmods::gmods`: manifests, selections, catalog records, version constraints,
  dependency resolution, and ordered content roots.

## Add To A Project

The intended integration path is vendored source with CMake `add_subdirectory`.
Put `gsexp` and `gmods` somewhere under your project:

```text
third_party/
  gsexp/
  gmods/
```

Then wire them into CMake:

```cmake
set(GSEXP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GSEXP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/gsexp)

set(GMODS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GMODS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/gmods)

target_link_libraries(my_game PRIVATE gmods::gmods)
```

For sibling development checkouts, `gmods` defaults `GMODS_GSEXP_SOURCE_DIR` to
`../gsexp`.

## Basic Use

```cpp
gmods::LoadManifestResult base =
    gmods::load_manifest_file("mods/base/package.lisp", "mods/base");
gmods::LoadManifestResult hats =
    gmods::load_manifest_file("mods/hats/package.lisp", "mods/hats");

gmods::Selection selection;
selection.enabled = {"base", "hats"};

gmods::ResolveResult resolved =
    gmods::resolve_packages({base.manifest, hats.manifest}, selection);

for (const gmods::ContentRoot& root : resolved.content_roots) {
    // Pass root.path into gassets manifest loading.
}
```

## Build

```sh
./scripts/build.sh
```

## Run Demo

```sh
./scripts/run.sh
```

See [docs/spec.md](docs/spec.md) for the file formats and resolution rules.
