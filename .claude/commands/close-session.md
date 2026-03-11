You are closing a work session. Your job is to preserve institutional knowledge before context is lost.

## Step 1: Audit the conversation

Review the full conversation and identify:

1. **Decisions made** — architectural choices, design directions, trade-offs resolved
2. **Patterns established** — conventions, workflows, naming schemes that should persist
3. **Corrections received** — anything the user corrected you on (these MUST be saved to prevent repeating mistakes)
4. **Deferred work** — things explicitly postponed with intent to revisit
5. **New tools/commands/scripts** — anything added to the repo that future sessions should know about

## Step 2: Read current memory

Read the memory file at `~/.claude/projects/-Users-vojtechhouzvicka-psp-BAGRR/memory/MEMORY.md` and identify:
- What's already stored (don't duplicate)
- What's outdated (update or remove)
- What's missing from this session

## Step 3: Update memory

Write updates to the memory file. Rules:
- **Merge, don't append** — integrate new info into existing sections
- **Be concise** — one line per fact, no prose
- **Only store stable knowledge** — skip anything speculative or in-progress
- **Keep it under 200 lines** — this file is always loaded into context, so every line has a cost
- **Remove stale entries** — if something changed this session, update the old entry rather than adding a new one

## Step 4: Check for uncommitted work

Run `git status` and `git diff --stat`. If there are uncommitted changes:
- Ask the user if they want to commit before closing
- If yes, create an appropriate commit

## Step 5: Summary

Present to the user:
- What was saved to memory (brief list)
- What was updated/removed
- Any uncommitted work flagged
- Suggest: "Context is preserved. Safe to start a new session."

$ARGUMENTS
