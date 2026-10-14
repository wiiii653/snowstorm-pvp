# Task execution rules

1. Read root agent instructions and the guides relevant to the task. Inspect actual
   source and dependencies; distinguish planned features from implemented ones.
2. Identify the current milestone and define an observable completion condition.
   Resolve routine choices within documented constraints; record consequential
   new decisions or open questions in the owning guide.
3. Implement the smallest coherent change. Keep dependency boundaries intact and
   avoid unrelated refactoring or deferred feature work.
4. Build affected targets and run meaningful tests. For documentation-only work,
   check relative links, terminology, and consistency instead.
5. Update instructions and feature status when behavior, build commands, protocol,
   or scope changes. Do not leave contradictory defaults in separate documents.
6. Report what changed, what was actually validated, and any remaining blockers or
   limitations. Never claim an unavailable check passed.

After bootstrap, each completed implementation task must leave the build working.
If the starting state is broken, identify it explicitly and avoid hiding failures.
Do not create commits, push changes, or publish releases unless requested.
