# Induct

Induct is a GUI library for [Reduct](https://github.com/KaiNorberg/Reduct). It aims to provide a flexible, composable and declarative way to build GUIs with easy C integration.

> *Induct is still in very early development and this README is more of a design document than actual documentation.*

## Setup

Induct requires Reduct and on Linux, X11 with Xrender, Freetype, and libpng. It can be built using CMake:

```bash
cmake --preset release
cmake --build --preset release
```

Presets are also provided for `debug` and `testing`.

The example programs load the final `induct.rdt.so` file via the include paths, as such to change which preset is being loaded specify a different include path to your reduct command:

```bash
reduct -I build examples/counter.rdt          # release
reduct -I build-debug examples/counter.rdt    # debug
```

> The `testing` preset will need to be ran via a reduct binary also compiled with its `testing` preset.
