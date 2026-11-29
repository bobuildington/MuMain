# MU Helper upgrade — resumable work

Only Track A is authorized. Do not implement Living World bots, change the live Pi,
merge, publish or deploy without the owner's approval. The owner authorized the
isolated branch push and draft PR for hosted builds on 2026-11-29. The separate buff-movement
fix is an external dependency, not work to reproduce here.

## Audit

- Client fork: bobuildington/MuMain, main d5d67b36; isolated local branch
  `codex/mu-helper-upgrade`. The buff fix remains on its own branch/PR.
- Server fork: bobuildington/OpenMU, master 15f31072, unchanged.
- Read-only SSH confirmed Pi Ethernet 10.77.77.2 and Wi-Fi 192.168.1.19.
  `openmu6-openmu-server-1` uses official `munique/openmu:latest`, host networking,
  image 9df9ec309e6ae3dbeab1695f9923e6890c847db7ec8d4deb888927921599d3ab.
  PostgreSQL 18 is healthy, published on localhost only. Its named volume remains
  `openmu6_openmu6_database`; no volumes or service settings were changed.
- One read-only sample: OpenMU CPU 20.24%, memory 1.059 GiB; database CPU 0%,
  memory 47.65 MiB. These are observations, not a capacity benchmark.
- Live configuration: normal EXP 100, master EXP 50, server-0 multiplier 1.
  Reset plugin enabled, required level 400, post-reset level 10, ResetStats true,
  legacy PointsPerReset 1500, multiplied by reset count; no configured point tiers.
  Points are an allocatable reset reward, not 1500 permanently added to each stat.
  Equipped pet/ring state was not inspected; no player records were exported.
- Existing client: MUHelper/MuHelper.cpp orchestrates farming; Automation owns
  casting, movement, pickup and skill rotation. The RmlUi helper window already
  supports legacy/modern themes, timed/conditional skills, potion thresholds,
  categories and localized substring pickup. Existing general retry/cooldown and
  action tests should be extended, not duplicated.
- Server MuHelper handles lifecycle/costs and serialized legacy settings;
  OfflinePlayerMuHelper/BuffHandler and Bots are separate server-controlled paths.
  Current bots already have hunting, parties, progression and reset handling.
  No bot implementation or persistence changes are authorized in this phase.

## Decisions and compatibility

Store exactly three named profiles under the existing per-install user folder,
isolated by server endpoint, account and character. Preserve the legacy packet
inside each profile, alongside versioned client-local settings. Do not extend the
wire packet or change server-side offline-helper interpretation. A missing file
seeds from current server settings; malformed/unknown files must remain intact.
Exclusions win; desirable inclusions precede legacy defaults. All conditions on a
rule are ANDed. Scarce space favors higher priority, never deletion or selling.
Defaults retain ordinary helper behavior; survival, reserves and priority combat
are opt-in. No invented potion, kill or EXP statistics.

UI intent: retain the existing docked helper and its three tabs. Advanced controls
belong in a separately scrollable section, using shared RmlUi fields/buttons and
item metadata selection; no new absolute screen coordinates or native widgets.
Both themes expose the same actions. Switching profile must not replace unsaved
edits silently or redirect a running helper.

## Implemented source (not a release)

Open **MU Helper → Other → Advanced helper**. The existing Hunting/Obtaining/Other
controls remain. Advanced has Profiles, Loot rules, Combat and safety, and Session
statistics sections. Both themes use the same validated click-driven selectors;
this engine's native select widgets are deliberately avoided. Long sections and
choice lists scroll within the helper pane. Initialization resets the current
profile's settings; Save commits that reset. It does not erase the other profiles.

### Loot rules and inventory

Search the actual loaded item database, then select a specific item, its item group,
or an equipment slot. The search returns at most 200 matches; narrow the query for
more. The selected identity remains selectable when the search changes. A family
means an item group (for example staves or body armor), not every piece of a named
armor set. Add separate rules for each desired Grand Soul piece.

Every condition is ANDed: identity/group/slot, minimum level, optional exact level,
and Luck/excellent/ancient set to Any, Required or Absent. For example, Grand Soul
Armor is group 8, number 18 (type 4114); choose minimum 3 and Luck Required. Exact 3
also refuses +4 and above. The other armor pieces are groups 7, 9, 10 and 11, number
18. Dragon Soul Staff is group 5, number 9 (type 2569); select the staff appropriate
to your current build rather than assuming an upgrade. Names come from the actual
localized item definitions, not name parsing in rule matching.

Precedence is explicit exclusion, highest matching inclusion priority, then existing
pickup defaults. Rules-only disables the last fallback. Priorities are 0–9, higher
first, nearest breaking ties. All rule conditions and priority appear in the saved
rule's selector. Remove a rule and add the adjusted rule to change it; at most 64
rules. No rule destroys, sells or discards an item.

Reserve cells defaults to 0. Low priorities preserve that reserve; priorities at or
above the configured scarce-space priority may use it. Native inventory placement
still must find a rectangle, including unlocked extensions, before chasing a drop.
Zen does not need cells. Conservative limitation: a full inventory may skip a drop
that could have merged into a partial stack; this avoids predicting server merges.
A rejected pickup/path has bounded retries and backoff, and a loot walk without
progress for six seconds is cancelled. No buff navigation was modified.

### Combat and survival

Smart priority defaults OFF. Enable it to choose one of all six attack-slot orders
for single targets and groups. Group threshold defaults to three nearby monsters
(range 2–20). Existing timed/conditional activation rules take precedence. Selection
checks actual learned skills, attribute requirements, cooldowns and the ordinary
client mana/AG costs; it does not start a cooldown. Optional post-cast mana/AG
reserves (0–100%, default 0) apply in smart mode. Repeated refused/not-ready priority
casts yield briefly so another slot gets a turn. Server damage/formulas are unchanged.

Existing health-potion controls remain. Optional mana potions default OFF, threshold
30% (0–100%). Helper potion requests are separated by at least 250 ms, the existing
helper cadence; the validated profile file permits 250–10000 ms. Health is serviced
before mana. Emergency stop defaults disabled; 1–50% stops the helper at or below
that health threshold. It is a stop, not teleportation or invulnerability. Death
stops automation; disconnect ends the helper session. Restart it yourself after
recovery. The ordinary cast path may also request mana potions; these helper request
counters are not an authoritative count of all potion consumption.

### Three profiles and recovery

Exactly three profiles are stored under the existing `Core::Platform::UserFolder()`:
`helper-profiles/<identity-hash>.json`. Names are 1–48 UTF-8 bytes. The full endpoint,
account and character identity is verified inside the file; the filename hash alone
never authorizes loading. A different IP alias is intentionally a different endpoint.
No password is stored. Missing files seed Farming/Bossing/Support from current server
helper settings, keeping the old configuration usable without a wire-format change.
The selected profile retains the unchanged legacy packet plus versioned client-local
advanced settings. The server/offline helper understands only the legacy portion.

Save updates the current profile. Stop the helper, choose a destination profile and
use Save edits and switch to save the old profile before loading the new one. A failed
write does not switch the active profile. Profile writes use the existing temporary-file
replacement mechanism. Oversized, corrupt, unknown-version, wrong-identity or invalid
legacy-packet files remain intact and cannot be overwritten by Save; server defaults
remain usable. The UI displays the failure. To recover, close the client, copy the
single affected profile file aside, then correct it or move it out of `helper-profiles`
and restart to reseed. Do not remove other characters' files. Back up this user-folder
subdirectory before installing/removing a test build. An older client ignores the
new local profiles and continues using the normal server helper settings.

### Statistics

The page refreshes at most once per second while visible. It shows active helper
seconds, normal/master EXP awards, normal EXP/hour, kill awards/deaths, confirmed
Zen/equipment/other pickups, helper potion requests and recovery events. Time pauses
on stop/disconnect; character changes reset counters. EXP is accumulated from award
deltas, not absolute totals, and saturates rather than wrapping. Extended kill-award
packets identify your killer ID; legacy kill-award packets are less precise. These
are observed session statistics, not a server ledger or a guaranteed count of every
kill/consumed potion. No periodic database writes or additional stat packets.

## Checklist

- [x] Read both forks' instructions; verify clean trees/remotes/revisions.
- [x] Read-only Pi topology, resources, EXP/reset configuration audit.
- [x] Create isolated client worktree; preserve external buff branch.
- [x] A1/A5 source: structured pickup, exclusions/priorities, inventory admission.
- [x] A6 source: three profiles, isolation, safe load/save and legacy seeding.
- [x] A2 source: optional single/AoE priority, cooldowns and resource admission.
- [x] A3 source: uncovered non-buff loot coordinate/stall/retry safeguards only.
- [x] A4/A7 source: survival controls, session safety and observed statistics.
- [x] Both themes: controls, metadata search, validation/errors and help.
- [x] Compiled pure C++ logic tests: 11 cases, 119 assertions passed locally.
- [x] Static suite: 73 checks passed during implementation; the 8 relevant checks
      passed again after UI/storage/CI-plan changes (sandbox fixture failures were
      rerun with access to their disposable temp directories).
- [x] Final RML syntax, theme drift, inline-geometry and transform guards passed;
      both themes' four offline HTML layout states were rendered and reviewed.
      These are layout previews, not in-game acceptance evidence.
- [x] Additional local preflight (2026-11-29): all 16 changed C++ translation
      units, including the native test sources, compiled to Linux x64 objects
      with Zig 0.14.1/Clang, C++20 and warnings as errors. Real pinned SDL/RmlUi/
      GLM/spdlog headers, the actual generated localization accessors and the
      NuGet v0.11.0 wire-size guards were used. This is compile-only validation,
      not Windows/macOS linking or native test execution.
- [ ] Native Windows build and integration tests: profile storage/legacy packet,
      smart combat and existing automation regressions. NOT RUN locally: no MSVC.
- [ ] Native in-game visual/input checks and existing-protocol launch/connect check.
- [ ] External buff-fix compatibility smoke check after integration is authorized.
- [x] Owner explicitly approved branch push/draft PR for hosted CI (2026-11-29).
- [ ] Owner reviews the built client and separately approves installation/deployment.
- [ ] STOP after Track A; obtain separate approval before Track B.

## Build and deployment gate

This PC currently has no MSVC C++ toolchain. Standalone policy tests were compiled
and run with Zig 0.14.1 locally (development tool only, not a client release). The full Windows client build uses
`cmake --preset windows-x64 -DBUILD_TESTING=ON`,
`cmake --build --preset windows-x64-release`, then
`ctest --test-dir out/build/windows-x64 -C Release --output-on-failure --parallel 4`.
Hosted CI requires a separately approved push; do not bypass that gate. UI syntax,
drift, geometry and transform guards must also pass before submission.

No ARM64 deployment is currently needed: this is client-first. If server changes
become necessary, build/test the affected .NET projects and present a cold database
and configuration backup/verification/rollback plan before any live deployment.

The prepared CI adjustment lets a fork draft PR build native tests and retain a
Windows test artifact. It does not merge, deploy or publish a release. Upstream's
existing draft/release policy is preserved. Branch publication is authorized; hosted build results must be verified on the exact PR revision.
Keep a visible-change PR draft until real before/after in-game evidence is available;
offline HTML layout previews are useful but do not prove native input/rendering.

Standalone policy build used from the client repository (PowerShell):

```powershell
& '../zig-tool/ziglang/zig.exe' c++ -std=c++20 -O0 -Wall -Wextra `
  -DDOCTEST_CONFIG_IMPLEMENT_WITH_MAIN -Isrc/source -Isrc/ThirdParty `
  -Itests/third_party/doctest tests/gamelogic/test_helper_policy.cpp `
  src/source/MUHelper/HelperLootRule.cpp src/source/MUHelper/HelperSettings.cpp `
  src/source/MUHelper/HelperProfileDocument.cpp src/source/MUHelper/HelperSessionStats.cpp `
  -o out/helper_policy_tests.exe
& './out/helper_policy_tests.exe' --no-colors
```

## Status / next resumable step

SOURCE IMPLEMENTED; Windows, Linux and macOS compile/link and native helper
profile-storage/combat tests passed in run 46274930469. NOT COMPLETE: the full test
suite and in-game acceptance still need to pass. No live Pi/client/server/bot
changes, releases or player exports. The approved
source publication is the isolated `codex/mu-helper-upgrade` branch and draft PR;
main is not authorized for a merge.

Next: fix the remaining test failures on draft PR #2 and inspect the exact
revision's hosted results, then provide an explicitly separate test client
and the acceptance checklist below. Never overwrite the owner's running client.

## Native-build failure review — 2026-11-29

CI run 46269123649 passed Quality Gates. Windows, Linux and macOS all stopped
at the same resource-admission expression: a legacy unparenthesized macro could
not accept the object-address argument. Direct lookup through the existing buff
map fixes that expression without changing the separate buff movement work.
A focused native regression covers the active Infinity Arrow mana surcharge.

Before another hosted build, the source/API review also corrected advanced UI
refreshes to use the window's lifecycle-safe binder (including theme teardown),
and the profile-storage test now sets SDL's cached environment explicitly before
resolving its isolated temporary user folder. A temporary local .NET 9 copy of
ResxGen produced the actual localization headers for the preflight; the original
.NET 10 project and runtime requirements were not changed.

The 73 static checks passed (the hook fixture needed Ninja selected on this PC),
the existing 11 runnable logic cases/119 assertions passed, and the affected
translation units are recompiled after corrections. The hosted full link,
integration tests and in-game acceptance remain required. No Pi or installed
client changes are part of this correction.

## Test-fixture failure review — 2026-11-29

Run 46274930469 compiled and linked on all three platforms; the helper policy,
profile-storage and smart-combat tests passed. The text-layout baseline stopped
before rendering because its projection did not supply advanced-helper bindings.
The fixture now uses the advanced preview state, real localized labels, repeated
dropdown choices and mixed text interpolation. Unknown bindings still fail; the
existing 1,290 native layout scenarios and their geometry assertions are retained.
Five source-only regression cases cover this projection, and all 50 localized
documents were prepared locally with the actual generated localization headers.
All 74 source-only checks passed, along with 11 policy cases / 119 assertions;
the changed native layout test also compiled to an object against the real headers.

Two Windows managed self-checks timed out waiting for an MSBuild server. All five
managed self-checks now disable persistent build servers and share a CTest resource
lock, retaining their existing assertions and timeouts. CMake's generated commands
were checked for all five. Four programs, including both timed-out checks, passed
locally in temporary .NET 9 copies (the installed SDK). The deferred-pipe check's
packet dependency requires .NET 10 and cannot run on that SDK. Production projects
still require .NET 10. All five subsequently passed on Windows in run 46291261473.

## Modern helper text overlap — 2026-11-29

Run 46291261473 passed compilation/linking and all tests except the text-layout
baseline on each platform. Its 30 modern-helper failures came from the Advanced
helper entry overlapping the Spanish PvP counterattack label: two lines, three
display scales and five classes. The entry now flows below Other's controls in
the scroll pane, uses the modern theme's reference-pixel button and wraps text.
Native geometry assertions keep it between the controls and extension notice.

A local headless probe built the pinned RmlUi/FreeType sources with the game's
math-expression setting, actual markup, fonts, scaling code and text-layout audit.
The Other page reproduced six modern failures across five languages/three scales
before the fix and zero after it, with the new geometry assertions passing. The
unchanged legacy Other-page diagnostics remained recorded. The probe uses an
in-memory UI-scale configuration and pre-expanded theme tokens; it is not a full
client build or visual/input acceptance. All five affected UI static checks and
six projection/reporting tests pass, and the changed full native test compiles.

Failed baselines now print up to 20 offending text lines and neighboring controls
from their CSV report without changing the test result or its existing assertions.
The full 1,290-scenario baseline and all cross-platform suites still run in CI.

## Owner acceptance checks after a successful native build

1. Close the existing client before testing; keep its installation and user-folder
   profiles safe. Use a separate client installation pointed at the same existing
   private server. Confirm ordinary login, character list and manual combat.
2. Confirm legacy helper settings load. Save distinctive settings/names in all three
   profiles, restart, and check each. Verify a second character starts separately.
3. In both themes open Other → Advanced. Check scrolling, each selector, typing,
   Save, Initialization, profile switching and errors; helper must be stopped to switch.
4. Add +3 AND Luck rules and an exclusion. Compare accepted/rejected real drops and
   priorities; check cell reserve, locked extensions/full inventory and no repeated
   chase of refused loot. Do not spawn valuable items merely for testing.
5. Set group/single slot orders, mana/AG reserve and cooldown skills. Check resource
   refusal yields, normal rotations with the feature disabled and no damage changes.
6. Test optional mana potions and a modest emergency-stop threshold in a safe area.
   Confirm death/disconnect stops the helper and session time pauses.
7. Compare observed EXP/pickups with a short session; verify request labels and reset.
8. Only after the separate buff fix is integrated, smoke-test ordinary helper buffs
   for compatibility. Do not reproduce or rewrite the external fix in this branch.
