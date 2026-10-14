# Coding rules

- Use C++17 without compiler-specific gameplay extensions.
- Write client and transport code against SFML 3.0.2. Use its typed event API,
  scoped enums, and vector parameters; do not copy SFML 2.x API examples unchanged.
- Use RAII, value semantics, and `std::unique_ptr` for exclusive dynamic ownership.
  Raw pointers/references may borrow; document lifetimes. Avoid shared ownership
  unless its need is explicit.
- Keep headers self-contained; use include guards or `#pragma once`. Avoid
  `using namespace` in headers and unnecessary public dependencies.
- Use const correctness and explicit units in names/types (`tick`, `seconds`, `units`).
- Prefer composition and small functions with explicit inputs over inheritance,
  global mutable state, singleton services, and hidden EventBus side effects.
- Validate untrusted data at boundaries. Use typed errors/results for expected
  failures; do not use exceptions for normal per-tick control flow.
- Avoid allocations and blocking I/O in simulation hot paths when practical.
  Measure before introducing complex optimizations.
- Enable strong warnings and treat warnings in project-owned targets as errors.
  Do not impose project warning policies on third-party dependencies.
- Use existing formatting once code exists; bootstrap should add a shared
  `.clang-format` before introducing competing styles.
- Add meaningful tests for gameplay rules, serialization, and bug fixes. Test
  behavior and edge cases rather than private implementation details.

Keep tuning in a shared validated configuration, not scattered literals. Do not
log secrets or raw untrusted payloads. Include session/tick context in server logs.
