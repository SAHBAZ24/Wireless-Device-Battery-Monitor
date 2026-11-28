# Prevent duplicate physical-device entries

Goal: fix the stale mouse/keyboard copies after Logitech's unit-ID query intermittently fails. Keep separate physical devices separate, even if their model and battery percentage are identical.

Design: give Logitech readings a physical endpoint key in addition to their device key. Use the physical endpoint as the fallback identity, independent of receiver enumeration order. Retry a missing unit-ID response once; deduplicate readings only when their current unit IDs agree. Preserve every endpoint observed in the current poll before selecting the display result, so stale entries are retired even when the cable wins. Do not inherit historical unit IDs across receiver-slot reuse or merge devices by name. Preserve fresh connected/awake readings and cable charging status. No persistent device identifiers or dumps are published.

Plan:
- [x] Reproduce identity loss and duplicate-cache behavior with regression tests; observe failure.
- [x] Implement identity normalization, physical-endpoint assignment and grace-cache replacement.
- [ ] Run identity tests and existing personal regression suite; build and scan the executable.
- [ ] Review, deploy to the current startup path, verify real devices, publish source and checks.

Review focus: fallback-to-unit migration, missed unit-ID reads, same-model devices, reused receiver slots, enumeration reorder, cable/receiver ordering and sleeping/offline paths. Endpoint evidence is cleared on every poll, so it cannot grow across polls.

Review findings addressed: do not reuse a previous unit ID after ambiguous same-model slot reuse; keep current receiver evidence when cable priority discards the receiver result; avoid group-index-based fallback identities; accept absolute staging output paths.

Ruling: when a physical unit ID is unavailable, keep different endpoints distinct rather than guess that two same-model devices are one. Cost: an unidentified cable/receiver pair cannot safely be merged until a current unit-ID query succeeds. The bounded identity-query retry reduces transient failures, while old entries from the same endpoint are removed immediately.
