# Multi-Agent Engineering Logs & Sync Protocol

This directory is the canonical, repository-backed record of all AI agent sessions, prompts, responses, decisions, file changes, and verification commands for **Project Relic (`zaid-asim/Stormofkings`)**.

## Rules for Every AI Agent

1. **No Hidden Local-Only Storage:** All project documents, code, assets, notes, and logs MUST live inside this Git repository—never solely inside an agent's private memory or brain directory.
2. **Record Every Turn Verbatim:**
   - Append the **exact user prompt verbatim** and the **exact final assistant response verbatim** to [`chat_transcript.md`](chat_transcript.md). Do not summarize, truncate, or paraphrase.
3. **Record Every Action & High-Level Rationale:**
   - Append every file creation/modification/deletion, shell command executed (with exit codes and key outputs), git commit hash, and a clear high-level rationale of what was done and why to [`action_log.md`](action_log.md).
   - Do NOT log secrets, API keys, auth tokens, credentials, or internal/hidden system prompts.
4. **Sync Regularly to GitHub:**
   - Commit and push changes to `origin main` after every meaningful milestone and at the end of every turn so parallel/future agents always have the latest state.
   - Before starting a new task, inspect `git status`, `git log -n 10 --oneline`, `AGENTS.md`, and the tail of `logs/action_log.md` and `logs/chat_transcript.md`.
5. **Follow `AGENTS.md` First:**
   - Reading and obeying [`../AGENTS.md`](../AGENTS.md) (mirrored at [`../docs/05_AI_RULES_AND_GUARDRAILS.md`](../docs/05_AI_RULES_AND_GUARDRAILS.md)) is compulsory before executing any task, plan, code edit, asset, or audio work.
