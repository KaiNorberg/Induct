# Induct

Induct is a GUI library for [Reduct](https://github.com/KaiNorberg/Reduct). It aims to provide a flexible, composable and declarative way to build GUIs with easy C integration.

> *Induct is still in very early development and this README is more of a design document than actual documentation.*

## Usage

There are three primary ways to utilize Induct, entierly using Reduct, using C scripting with a C host or using C scripting with a Reduct host.

### Reduct Only

Using Induct using only Reduct is as simple as importing Induct as a C module. Where the Induct module provides a set of functions for declaratively defining the GUI.

This is the most straightforward way to use Induct, and could be ideal for simple applications.

For an example of how this is done, see the [counter example](examples/counter.rdt).

### C Scripting with a C Host

Induct can be used in a C host application by including the Induct header and linking against the Induct library.

In this case, a simple Reduct script that returns a function which returns a widget tree could be used for markup. Meanwhile, the C host would be able to implement any scripting logic as needed.

This is the most flexible way to use Induct, but it requires more setup and may not be suitable for all use cases.

> TODO: Add an example of this usage.

### C Scripting with a Reduct Host

When utilizing the Induct module as described in [Reduct Only](#reduct-only), one could also utilize their own C modules to implement scripting logic, either for the whole widget tree or for specific handlers.

This could be usefull for cases where the handler logic is complex or performance critical, for example, a scientific application that needs to perform complex calculations in response to user input.

Note that this method would not require the use of a seperate build system as Reduct is able to compile C modules on the fly, for example, `(import "my_module.c" "clang")`.

> TODO: Add an example of this usage.
