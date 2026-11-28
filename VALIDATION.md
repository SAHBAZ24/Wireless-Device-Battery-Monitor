# Validation — 2026-11-20

Base: upstream v1.1.0, `7cc44f2b2c63341e2b478463c7467759837a74a9`.

## Completed local checks

- Windows x64 build with Microsoft C++ Build Tools and Windows SDK, static C++ runtime.
- Four personal-policy regression tests passed: stable metadata cannot enable official updates; report transport cannot open a network session; HeadsetControl transport cannot start a process; updater initialization leaves shared cache alone and disabled apply mode returns failure.
- Twelve selected upstream test programs passed: device aliases, alerts, history, runtime estimates, JSON output, labels, brands, update core, update signatures and three HyperX protocol suites.
- Both disabled standalone commands (`--report`, `--apply-update`) exited promptly with code 2.
- Microsoft Defender custom scan of the locally built executable reported no threats.
- Authenticode status: NotSigned (locally compiled personal executable).
- `git diff --check` passed.
- Local hardware discovery returned numeric battery readings for Logitech PRO X Wireless, Logitech PRO X TKL and HyperX Cloud III Wireless. The keyboard also reported charging. The initial headset query reported a disconnected link; after the headset was switched on, it returned a valid percentage. The user initially saw the old disconnected state in the widget; restarting the widget refreshed it, and the user confirmed the headset percentage was visible.
- A clean Windows GitHub Actions build, all selected regression checks and portable artifact upload succeeded for source commit `bf2369a59375892e02ea15f4e2230960bac8cad3`: https://github.com/SAHBAZ24/Wireless-Device-Battery-Monitor/actions/runs/44737652179

## Review and fixes

A separate static reviewer checked the personal-policy changes. Its findings were addressed: disabled report mode no longer enters a message loop without a window; disabled apply mode cannot fall through to widget startup; personal initialization cannot clean another installation's cached updater files; the README points to the personal build command instead of the upstream installer.

Compiler compatibility adjustments: capture the Razer report length explicitly in its lambda; select the Windows SDK's integer-reference type for MSVC. No Logitech or HyperX query logic was changed.

The completed executable was linked from successfully compiled objects; failed translation units and modified files were rebuilt. The checked-in default script performs a full build. A GitHub Actions workflow provides a fresh Windows build and the same selected regression checks on the personal branch.

## Duplicate-device fix validation — 2026-11-29

- Added physical-identity regression tests: fallback/unit transitions, receiver/cable ordering, same-model devices, receiver slot reuse, enumeration reorder and stale/offline readings.
- Added scripted-transport tests against the production Logitech driver: current unit ID, one bounded identity retry, physical-endpoint fallback, receiver removal and charging state. The test failed against the previous driver, then passed with the fix.
- A separate reviewer identified slot-reuse ambiguity, lost endpoint evidence during deduplication and enumeration-based fallback keys; the final implementation uses current-poll evidence and stable endpoint fallbacks to address them.
- Full staging build succeeded with an absolute output path. All 20 selected checks passed. Defender's custom scan reported no threats. Local executable remains unsigned.
- No actual hardware unit identifiers, physical paths or battery readings are committed.
- Deployed the validated executable to the existing Windows startup path with the previous executable backed up. A live query reported one mouse and one keyboard; the disconnected headset remained a separate single device.
- Source commit: `485e270d4eaa4a7b886f15d3347ce09cc49bbb73`. Local binary SHA-256: `8252cfc2906adf35cce69a348c9d8201c1ce66cbad76933a403993632f5dffbe`.

## Limits

This is a focused review, not a full security audit. A clean antivirus result does not prove safety. WinHTTP and shell APIs remain in the compiled application; the personal policy disables update/report entry points, while explicit support links can still open the user's browser. Native Bluetooth peripheral communication remains available. Upstream shared display settings and local history paths are retained. No device dumps, unit identifiers, battery readings or machine-specific paths are published here.
