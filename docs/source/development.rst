:orphan:

Developer Architecture
======================

This page describes the main C++ paths through the ``fastnumbers`` extension.
It is a map for navigating the implementation, not a detailed description of
the public API or of the numeric parsing algorithms.

Conversion flow
---------------

The common scalar conversion path is:

.. code-block:: text

   Python call
       |
       v
   fastnumbers.cpp: Python extension wrapper
       |
       v
   Implementation::convert
       |
       +--> extract_parser: choose a parser for the input representation
       |        |
       |        v
       |     Evaluator: use the parser with options and the target type
       |        |
       |        v
       |     RawPayload: value or low-level ErrorType
       |        |
       |        v
       |     Payload: Python object or an action to resolve
       |
       v
   Resolver: apply configured success, failure, and special-value behavior
       |
       v
   Python result

The extension module is initialized by ``PyInit_fastnumbers`` in
``src/cpp/fastnumbers.cpp``. Its method table exposes the Python-callable
functions. Those wrappers parse arguments and options, then call into the C++
implementation. The wrappers also establish the Python exception boundary.

``Implementation`` in ``src/cpp/implementation.cpp`` coordinates the common
conversion flow. ``collect_payload`` calls ``extract_parser`` in
``src/cpp/extractor.cpp``. The extractor selects a parser based on the input:
numeric Python objects use ``NumericParser``; strings, bytes, bytearrays, and
supported buffers generally use ``CharacterParser``; some non-ASCII Unicode
inputs use ``UnicodeParser`` or are transformed for character parsing.

The parsers return ``RawPayload`` values: a ``std::variant`` containing either
the result value or an ``ErrorType``. Depending on the parsing operation, the
value can be a C++ number or a Python object. ``Evaluator`` combines the
selected parser, the requested target type, and conversion options; it maps
low-level errors into a ``Payload``. A ``Payload`` holds either a Python
object or an ``ActionType`` describing an outcome that still needs handling.
``Resolver`` turns that payload into the final Python result, applying the
configured behavior for cases such as invalid input, type errors, overflow,
underflow, infinity, or NaN.

For APIs that accept an iterable, ``choose_execution_scheme`` selects whether
to convert one value, build a list, or return a lazy iterator. Each item still
uses the conversion callable supplied by the wrapper.

Related paths
-------------

Not every operation follows the scalar conversion flow above:

* **Checks and type queries** use ``Implementation::check`` or
  ``Implementation::query_type``. They collect number-type flags and decide
  whether the input is acceptable or which Python type it represents; they do
  not resolve a conversion ``Payload``.
* **Array conversion** uses a separate path. ``array_impl`` selects an output
  type, ``CTypeExtractor`` converts each input to a C value, and the iteration
  and array-population helpers write values into the output buffer.

Where to look
-------------

* ``src/cpp/fastnumbers.cpp``: Python extension initialization, exposed
  functions, argument handling, and calls into the implementation.
* ``src/cpp/implementation.cpp``: common conversion, checks, type queries,
  iterable handling, and array conversion orchestration.
* ``src/cpp/extractor.cpp`` and ``include/fastnumbers/extractor.hpp``: input
  representation detection and parser selection.
* ``include/fastnumbers/parser/``: parser implementations for numeric,
  character, and Unicode inputs.
* ``include/fastnumbers/evaluator.hpp``: interpreting parsed input according
  to the requested operation and options.
* ``include/fastnumbers/payload.hpp``: ``RawPayload`` and ``Payload``, the
  variants used to pass values and conversion outcomes between layers.
* ``include/fastnumbers/resolver.hpp``: turning ``Payload`` outcomes into
  Python results.
* ``include/fastnumbers/user_options.hpp``: shared conversion options.
* ``include/fastnumbers/ctype_extractor.hpp`` and
  ``include/fastnumbers/iteration.hpp``: helpers used by iterable and array
  conversion paths.

When changing behavior, trace the relevant Python wrapper through the
appropriate path above. Similar public functions may share the same lower-level
components while configuring different target types or options.
