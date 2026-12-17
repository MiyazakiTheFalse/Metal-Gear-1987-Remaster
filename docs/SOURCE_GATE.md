# Public source acceptance gate

Run `python tools/run_source_gate.py --compiler g++` from the checkout root. The runner executes independent structural validators, Python contract tests and the portable C++ regression suite, reporting every failing command and exiting nonzero if any fail.

The gate deliberately excludes private J2ME inputs, native Unreal compilation, generated assets, and packaged controller playtests. It cannot establish source-edition playback or gameplay acceptance. Use the current Unreal build guide and delivery tracker for those gates.

The keycard continuity regression is included in the existing portable suite. The gate does not rewrite generated files: stale generated documents fail validation rather than being silently repaired.

The late integration regression checks exclusive sector ownership, bounded local radar and checkpoint recovery with invalid, absent and earned evidence. The B2 clearance regression checks fixed pads and reversible routes. The fix-log validator checks stable IDs, evidence, backlog coverage and closure requirements; it does not certify a fix. See [campaign acceptance](CAMPAIGN_ACCEPTANCE.md).

Windows packaging invokes this same runner after full Python test discovery. Native diagnostic report parsing is tested here with synthetic inputs; it does not produce actual UBT evidence.

Source-fidelity tests check the public case register, synthetic mismatch detection, candidate card extraction and non-destructive private worksheet creation. A real private archive run is separate and no static result authorizes a canonical binding.
