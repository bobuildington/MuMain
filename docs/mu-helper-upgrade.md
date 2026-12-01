# MU Helper: profiles and detailed loot rules

This branch implements exactly three named character profiles and detailed pickup
rules. The normal helper owns attacking, skill rotation, buffs and potions. The
experimental combat priorities, emergency controls, detailed statistics and
inventory reserves have been removed. Two read-only experience rates remain. No OpenMU server change is required.

## Profiles

Open Other Settings -> Profiles / loot. The editor has Profiles and Loot rules
pages. Click one of the three named profile buttons to save the current settings
and switch; stop the helper first. Rename the current profile in its name field
and click Save profile. Each profile includes the ordinary helper settings and
its own loot rules. Profiles are scoped to server endpoint, account and character.

Malformed, oversized, future-version or wrong-owner files are left intact.
Writes use the existing atomic JSON writer. Version-1 profiles load with their
loot rules retained and retired combat options ignored. Saves use version 2 so
older experimental clients refuse multi-item rules rather than interpreting them
as unrestricted pickup. Retain a copy of the user folder before client downgrades.

## Detailed pickup

1. Find items by name, for example Grand Soul.
2. Select All matching items, or one exact result from the item lookup.
3. Set Minimum level to +3 and Luck to Required. Excellent and Ancient can stay Any.
4. Click Add rule, then Save profile.

All matching items stores the actual item IDs returned by that search, including
Grand Soul Shield, Helm, Armor, Pants, Gloves and Boots. It does not mean every
item in the armor category. The saved selection is stable across item-language
changes. Narrow searches returning more than 200 matches before selecting all.

Excellent, Ancient and exclusions are optional under More options.

Every condition is ANDed: the example accepts Grand Soul at +3 through +15 only
when Luck is present. +2 with Luck, +3 without Luck and unrelated items fail it.
An inclusion rule replaces ordinary pickup for its item identities, so Pick all
or an old keyword cannot bypass its minimum level/options. Unrelated ordinary
pickup choices such as Zen continue normally. There is no new global rules-only
mode: use the ordinary Obtaining tab for the old looter. Exclusions win over inclusions.

Click a saved rule to edit its conditions; Update rule replaces that row. New rule
clears the editor, and Remove deletes the selected rule. Existing legacy exact
level/slot/category selectors remain in stored rules and summaries; selecting a
new lookup identity replaces old category/slot selectors. The maximum is 64 rules.
Legacy helper packets and offline-helper server behavior are not extended.

## Experience rates

Only XP/hour and Master XP/hour are displayed, as whole numbers. They count actual
server awards while the helper runs. Starting a new run resets the sample; stopping
freezes it and ignores later awards. Each rate is XP divided by active seconds,
multiplied by 3,600, with a one-second startup floor. Totals/rates saturate safely.
The UI refreshes these two fields at most once a second; no combat decisions or
extra network requests are involved.

## Startup and buff corrections

The next Windows build also preserves the helper's validated self/party buff aim
through nested skill
target checks, so an unrelated mouse selection cannot turn a self buff into a
walk. Manual targeting and valid ally approach behavior stay unchanged.

The local renderer defers optional HDR scene pipelines until post-processing
actually requests them, at a frame boundary. Classic skips this extra pipeline
pass; ordinary scene initialization remains. The change has not been timed on the
owner's GPU or installed. Standalone policy/scope checks pass. The owner has
approved one Windows-only build after local review; full client and live gameplay
verification remain pending its results.

The helper rechecks a chosen drop against the current pickup rules before each
pickup attempt, including while approaching it. A reused drop slot or changed
rule cannot carry over the previous item's pickup permission. Disappeared drops
are ignored. This does not change return-to-start, chasing or buff movement.
Movement alone is not evidence of a pickup: verify whether an unwanted item
actually appeared in the inventory. Ordinary Jewels/Excellent/Ancient categories
still apply to items without a matching specific-item rule.

## UI

The editor expands to a wider, flow-based surface while the three ordinary helper
tabs keep their normal size. Both themes use reference-pixel controls inside the
scaled dock; labels, inputs and lists occupy distinct rows. Dropdowns and saved
rules scroll within bounded lists, and the whole editor scrolls when necessary.
Back returns to the ordinary helper. Profile/rule saving stays explicit.

## Validation and current status

Windows run 46482471964 compiled and linked successfully: 3,422 of 3,423 test
entries passed. The remaining Rage Fighter buff regression had two fixture errors.
It set the character key but shadowed the separate logged-in `HeroKey` read by
the packet sender, producing target 0 instead of 512. It also retried its second
cast without advancing the skill cooldown consumed by the first cast.

The fixture now sets and restores the logged-in identity and advances the normal
cooldown clock between refreshes. It additionally verifies that an early retry
is refused without emitting a packet. All six variants still require the exact
six-byte zero-step stop and seven-byte self-targeted buff, rejecting actual
walking, wrong targets and extra bytes. No production combat, pickup, renderer
or CI-gate code changed in this correction.

The corrected Windows test source compiles locally with its native-AOT transport
code enabled and warnings treated as errors. A focused native fixture check
reproduced the old 0-versus-512 identity failure, then passed 55 assertions with
the corrected setup and production cooldown methods. All 74 source-only checks
passed (one local hook test needed the Ninja environment before passing on
recheck), and pinned formatting passed. These focused checks and the earlier
native-AOT packet captures do not execute the full linked client test. The
corrected hosted MSVC run and owner gameplay checks are still required.

The previous revision 571cfaf0 passed all required Windows/Linux/macOS CI checks in
run 46299442225, but owner testing found cluttered legacy UI and intermittent image
strips. This narrowed revision replaces those helper screens and restores the
default combat and pickup movement to the branch's main baseline. XP observation
hooks only record awards and helper start/stop times.
It does not claim the independent graphics symptom is fixed.

Current local checks:
- Eleven pure loot/profile/rate cases, 492 assertions pass. Tests cover all six Grand Soul
  identities over levels 0..15 with/without Luck, ordinary-pickup bypass protection,
  exclusions, profile ownership/corruption and version-1 migration/version-2 writes.
- A local headless probe using pinned RmlUi/FreeType, actual fonts, markup, scaling
  and text audit checked 180 theme/language/scale/page scenarios. Both new pages
  have zero failing text lines in both themes; modern ordinary tabs have zero.
  Existing ordinary legacy diagnostics are outside this editor change.
- The probe also executes the new editor scrolling/reachability and geometry
  assertions. It uses in-memory UI-scale settings and token-expanded styles, so
  it is native layout evidence, not full client rendering/input acceptance.
- Native CI now adds 450 editor scenarios across both themes, five languages,
  three display scales, two pages (plus expanded optional loot fields) and five classes. Original 1,290 baseline
  scenarios remain enabled. Failed runs print bounded offending-text diagnostics.
- A native integration case loads the shipped item database and checks actual ITEM
  level/Luck fields for all Grand Soul results, including localization and Pick-all
  bypass protection. It compiles locally; execution is pending the hosted build.
- UI/profile/loot integration sources compile locally against the pinned headers;
  the affected architecture/discovery/UI static checks pass.

Full native builds/tests on the current revision and owner gameplay acceptance
remain pending. PR #2 stays draft. No main merge, Pi changes or automatic client
binary replacement is authorized by the local tests alone.

## Character stat points

The preceding client at `23971e35` passed Windows CI run `46665516472`; the owner
reports that it works and starts faster. The stat-point update below has passed
74 local source-only checks, pinned formatting, Windows object compilation of
all four changed C++ units, and ten native budget tests (193 assertions). A
headless fixture executing the actual UI/receiver method bodies reproduced the
old excess requests and unsigned wrap, then passed eight corrected cases (28
assertions) with both real packet layouts. Its game services are test doubles;
the complete hosted MSVC build and owner gameplay test remain required.

Character-window clicks now reserve available points until their server replies
arrive. Rapid clicks, including a mouse's three-click button, can spend only the
available budget across all attributes. Pending clicks are excluded from the
displayed spendable count in both themes. Replies consume that budget once;
legacy and extended replies clamp subtraction at zero instead of wrapping to
65,535. Invalid stat IDs and truncated replies are ignored.

Reservations belong to the character session, so reopening the window or changing
themes does not release them. New level-up points become spendable without
discarding older pending requests. A request the server never answers stays
reserved until reconnecting or entering a fresh world session; there is no timed
refund that could permit duplicate spending. This client protection does not
replace the server's own point limit: the existing server still deliberately
allows GM characters to allocate without earned points. A separate server fix
will remove that exception from ordinary point spending. Existing character stats
are not reset by this client update. Data and fonts are unchanged.

## Graphics investigation (independent of helper combat)

The owner's Intel HD Graphics 520 uses driver 30.0.100.9865. Missing fonts caused
an earlier generic renderer-startup dialog; matching assets fixed that startup
issue. The current intermittent strip of the game image disappears on focus loss.
No corresponding GPU error was found in the startup/render logs.

The new installation used Borderless/VSync-on/uncapped settings, while the old
working client used Fullscreen/VSync-off/60 FPS. A separate desktop test BAT uses
Direct3D 12, windowed 1280x720, VSync off and 60 FPS, with a fresh MU_USER_FOLDER.
It keeps the regular BAT/server address/configuration/profiles unchanged. Two test
attempts initially took minutes to create their windows; both later opened. They
were not killed because the process safety check detected the new windows.
The owner confirmed the strip is gone under Direct3D 12, and the test log confirms
the actual driver is direct3d12/dxil. Its windowed 1280x720, VSync-off and 60-FPS
settings were then applied only to the new client's normal config, retaining a local
config backup and all non-graphics lines. The regular BAT, server address, login
fields and profile files were unchanged. No graphics driver or Pi changes occurred.

## Packaging and gameplay acceptance

A usable client needs matching runtime files, Data AND fonts. Do not pair a new
executable with a random older Data release or omit the separate fonts directory.
The previous tested assets were installed only into the new desktop test client;
that revision's previous Data/fonts remain in its rollback directory. The original
Desktop/MuMain installation and Pi were untouched.

After the current native CI passes, stage its runtime and matching asset changes
in a separate/closed test client. Keep MU Main Pi.bat pointed at 10.77.77.2:44406.
Do not mix native DLL versions or overwrite a running client.

Owner checks still needed on the current binary:
- Both themes: Profiles/Loot pages, optional fields, selectors, scrolling, rule edit/remove/save.
- Normal and master XP/hour while running, then stopped/restarted.
- Save distinct settings in all three profiles, restart and verify each profile.
- Grand Soul +3-and-up AND Luck across real drops, with ordinary pickup also on.
- Ordinary helper combat/buffs/potions remain as before.
- Confirm graphics stability with the selected renderer/display settings.
- Add genuine in-game before/after screenshots/video before marking PR ready.

Living World remains design reference only; no bots or server work are included.
