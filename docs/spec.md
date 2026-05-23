# gmods Specification

`gmods` owns package and mod identity. It decides which packages are available,
compatible, enabled, ordered, installable, and visible in catalogs.

It does not load concrete assets or run scripts.

## Responsibilities

1. Load and save strict S-expression package manifests.
2. Store package id, title, author, version, description, compatibility,
   dependencies, optional dependencies, conflicts, APIs, content root, scripts,
   tags, and required/default-enabled flags.
3. Resolve enabled package order.
4. Validate missing dependencies, disabled dependencies, conflicts, duplicate
   package ids, version constraints, and dependency cycles.
5. Load and save enabled/disabled selection files.
6. Load and save remote catalog records.
7. Represent install state and catalog file metadata.
8. Emit ordered content roots for `gassets`.

## Not Responsible

1. No asset manifests.
2. No image/audio/animation loading.
3. No Lua runtime or sandbox.
4. No menu UI.
5. No Gubsy `EngineState`.
6. No HTTP client in core.
7. No old `info.toml` or `manifest.json` compatibility.

## Package Manifest

```lisp
(package
  (id "base")
  (title "Base")
  (author "vega")
  (version "1.0.0")
  (summary "Required base package")
  (description "Longer description")
  (game_version "0.1.0")
  (content_root "mods/base")
  (required true)
  (dependencies)
  (optional_dependencies "debug_tools >=1.0.0")
  (conflicts "old_base")
  (apis "assets" "items")
  (scripts
    (script (stage "settings") (path "settings.lua"))
    (script (stage "content") (path "content.lua"))
    (script (stage "runtime") (path "runtime.lua")))
  (tags "core"))
```

## Stage Names

1. `settings`: package settings/default declarations.
2. `content`: data/content/prototype declarations.
3. `runtime`: runtime script/event entry points.

These correspond to Factorio's `settings/data/control` idea but use names that
are clearer for this stack.

## Dependency Rules

1. Dependencies are strings: `"package_id"` or `"package_id >=1.2.0"`.
2. Supported operators: `=`, `!=`, `>`, `>=`, `<`, `<=`.
3. Missing required dependencies are errors.
4. Disabled required dependencies are errors.
5. Conflicts are errors when both packages are enabled and the conflict version
   constraint matches.
6. Required packages cannot be disabled.
7. Load order is dependency depth first, then package id.

## Selection File

```lisp
(mods_selection
  (enabled "base" "hats")
  (disabled "debug_tools"))
```

If `enabled` is empty, all default-enabled packages are active except disabled
packages. Required packages are always active.

## Catalog

Catalog records mirror package metadata and add install data:

```lisp
(catalog
  (package
    (id "hats")
    (title "Hat Pack")
    (version "1.0.0")
    (download_url "https://example.invalid/hats.zip")
    (content_hash "...")
    (signature "...")
    (total_bytes 1234)
    (files
      (file (path "package.lisp") (size 100) (hash "...")))))
```

Network fetch/install code belongs in an edge adapter or host program. Core owns
the record shape.
