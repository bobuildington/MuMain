# Future Living World design — NOT AUTHORIZED FOR IMPLEMENTATION

TRACK B — OPENMU LIVING WORLD BOTS (FUTURE PHASE: DESIGN REFERENCE ONLY; DO NOT IMPLEMENT YET)

STRICT PHASE GATE: Preserve this design as the specification for a later Codex task. Do not edit bot code, enable/disable bot plugins, generate/reset bot accounts, create bot tables, or run bot migrations in the current task. After TRACK A is finished, summarize what we would do next and WAIT until I separately approve starting Living World development.

DESIGN BASELINE
- Friendly solo MMO: balanced combat, naturally friendly but varied personalities, optional PvP, no forced grouping, no bot griefing.
- Slow background progression. When OpenMU/its containers are stopped, world progression is frozen. Do not award unattended catch-up EXP, items, or resets after a long shutdown.
- Current OpenMU server bots already may have autonomous hunting, travel, equipment, reset/master progression, parties, personal stores, and chat plugins. Audit the ACTUAL fork and extend what exists instead of duplicating or replacing it.
- Bots must obey ordinary player action validations and item/currency rules. No magical items, unlimited Zen, teleportation bypass, stat advantages, or invented events.

B0. Current state inventory
- Identify existing OfflinePlayer/server bot loops, bot account/persistence model, population plugin, presence rotation, Bot chat plugin, Bot merchants, game events, and AI helpers. Identify what already works and what is deliberately unsupported.
- Record current bot performance using authorized read-only observations; later benchmark on a safe test environment. Do not conflate existing bot population with player-connected client instances.

B1. Persistent generated identity and routines
- When a NEW bot is created, generate a unique, seeded, stable personality, preferences, playstyle, social tendencies, home town, typical session length/break preferences, activity weights, routine variation, and short/long-term goals. Persist this ONCE. Never regenerate them on normal restart or upgrade.
- For existing bot accounts, provide a one-time, idempotent non-destructive backfill. Do NOT use Reset bots/Purge bots to assign personalities.
- Use behavioral archetypes as weighted tendencies, not rigid scripts: dedicated grinders, casual adventurers, social helpers, collectors/merchants, explorers, boss hunters, etc. Keep natural variety within each type.
- Schedules should be individualized and believable, with staggered logins/logouts, town visits, hunting, shopping, rest, events, and possible party sessions. A valid interruption (friend invitation, event, danger, resource shortage) can temporarily redirect the plan. The schedule's seed/identity persists; actual activities evolve naturally.
- Because the Pi is often switched off, avoid absolute real-world schedules that make favorite bots never appear. Prefer a persisted server-active-time scheduling cycle with real-world clock as a soft preference for greetings or activity weighting. Server-active time pauses when containers are off. Persist progress across restart.

B2. Goals and decision model
- Use a lightweight utility/goal-planning layer ABOVE the existing fast combat/navigation logic. Long-term decisions should run much less frequently than combat ticks and be event-driven where possible.
- Maintain one immediate activity, a short goal, and a long-term goal per bot. Select decisions using persona preferences, class, level, equipment, resources, location, relationships, nearby people, current world events, and some seeded variation.
- Avoid unnatural repetitive flip-flopping. Apply minimum activity durations, cooldowns, hysteresis, cancellation reasons, bounded travel, and safe fallbacks. Keep an explanation/debug mode showing why each bot chose an action.

B3. Persistent relationships, memory, and social behavior
- Track familiarity, trust, friendship, shared-party history, significant boss/event experiences, and recent encounters with human players and other bots. Store compact structured events with retention/pruning, not unlimited chat transcripts.
- Bot chat should refer to ACTUAL recorded events and real current circumstances, with personality-appropriate variations. Reuse OpenMU's existing chat system/rate limits and never flood local chat or /post.
- No external AI model, network call, paid API, or always-running LLM is required. Use deterministic/rule-based dialogue first. Any optional LLM integration must be explicitly opt-in later.
- Make naturally friendly companions recognize prior teammates, remember prior adventures across restart, and occasionally initiate appropriate parties. They must also have independent relationships with each other. No fabricated memories or claims of unperformed actions.

B4. Cooperative behavior
- Improve party roles within actual available class skills: support/healing/buffing, ranged positioning, damage focus, cautious retreat, sensible leader following, and avoiding repeated impossible targets.
- Human party members take precedence over independent goals during the party. No bot should abandon a human mid-fight for routine housekeeping; returning to autonomous goals after the party is appropriate.
- Solo play remains viable; parties help without removing challenge. Respect map requirements, tickets, combat rules, and player-count limitations. No forced PvP or hostility.

B5. Performance-aware activity and simulation tiers
- Build a resource-budgeted population manager for the Pi. Inspect CPU, memory, game loop latency/tick duration, DB activity, and current active bot count. Set reasonable initial test caps, then tune from real Pi measurements rather than assuming a particular maximum.
- Tier 1 FULL ACTIVE: ordinary OpenMU bot characters with real combat, movement, inventory actions, and visibility.
- Tier 2 ABSTRACT BACKGROUND: not actively instantiated in the world; periodic lightweight, conservative simulated activity, without continuous pathfinding/combat. Only award permitted slow progress based on valid inputs and configurable caps; do not generate rare boss drops, quest completions, or free reset rewards. Make every transition transactional and exclusive: never control the same character twice, and never create a second persistence owner.
- Tier 3 RESTING: saved character with no activity or rewards until next scheduled session.
- Under load, postpone new activations, pause optional background computations, and let distant nonessential active bots naturally log out. Do NOT despawn bots in sight, in human parties, in active trades/events, or during combat merely to meet a budget.
- Reserve enough room for real human players and their companions. Do not falsely report abstract/resting bots as actually online. Handle activation after restart without duplicate actions or corrupted state.
- Start with an illustrative pilot of approximately 50 generated bots and around 20 active at most ONLY if measurements support it; automatically scale conservatively. These are initial test suggestions, not hardware promises.

B6. Social world extensions (after B1-B5 are solid)
- Plan and, where feasible in a later tested phase, add persistent AI friendships/guild memberships, cooperative objectives, and sensible marketplace behavior using existing OpenMU guild/personal-store mechanics.
- Bots should use legitimate earned items and money. Direct trading or bot purchasing, if added, needs strict item ownership, rollback, anti-dupe, money conservation, and anti-exploit tests.
- Future expansion hooks should support adventures, boss objectives, and repeatable quests, but do not begin a large content redesign before the bots and helper are stable.

LIVING WORLD ACCEPTANCE TESTS
- A new bot gets a unique yet stable persona and routine; restart and update do not reshuffle them. Existing bots receive safe migration without data loss.
- Bots exhibit different priorities based on traits, goals, and resources, but remain approachable and useful companions.
- A bot remembers a recorded party adventure after restart and can reference it correctly; invalid/expired memories are not presented as facts.
- Routine interruptions work, activities eventually resume, and scheduler does not oscillate rapidly.
- A server shutdown creates NO fictitious offline catch-up rewards. Slow background rewards are bounded, repeat-safe, and never create impossible items/levels.
- A bot is never owned by two simulators; switching between active/background/resting cannot duplicate items, money, XP, or actions.
- Load regulation protects player responsiveness, doesn't visibly pop characters out of existence, and leaves capacity for human connections.
- Real combat, pathfinding, class skills, parties, admin functions, and existing bots remain functional.
