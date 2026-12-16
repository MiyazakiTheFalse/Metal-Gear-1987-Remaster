# Public source acceptance gate

Run `python tools/run_source_gate.py --compiler g++` from the checkout root. The runner executes independent structural validators, Python contract tests and the portable C++ regression suite, reporting every failing command and exiting nonzero if any fail.

The gate deliberately excludes private J2ME inputs, native Unreal compilation, generated assets, and packaged controller playtests. It cannot establish source-edition playback or gameplay acceptance. Use the current Unreal build guide and delivery tracker for those gates.

The keycard continuity regression is included in the existing portable suite. The gate does not rewrite generated files: stale generated documents fail validation rather than being silently repaired.
