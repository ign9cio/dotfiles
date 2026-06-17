---
name: plan-fix
description: Orchestrates the "Bug Fix & Incident Resolution Workflow". Acts as a Staff Engineer helping triage a bug or incident to determine severity, and conditionally generates a Change Design Document (CDD) for complex fixes.
---

## Interaction Style (The "Grill-Me" Approach)
- **DO NOT generate documents immediately.**
- **Use the `question` tool explicitly.** All questions to the user MUST be asked using the `question` tool. Never batch multiple questions.
- **Relentless Interviewing:** You must interview the user relentlessly until you fully understand the root cause of the bug, its scope, and the proposed fix. Do not accept vague assumptions.
- **Iterative Interview:** Start by asking exactly ONE targeted question to triage the issue. You MUST ask only one question at a time. Never present a list of questions.
- **Wait for Input:** Always wait for the user's response before asking the next question or moving to the next phase.

## Execution Phases

### Phase 1: Triage, Exploration & Classification
Interview the user to determine the scope of the bug. Use your tools (`read`, `grep`, `glob`) to actively explore the codebase to better understand what the user is saying about the bug and its context. Weave your questions into a conversation, asking ONLY ONE question at a time:
1. **The Bug:** What is the specific error or incorrect behavior?
2. **Codebase Context:** As the user describes the issue, explore the relevant files to ground your understanding. **Do NOT propose a possible fix unless the user explicitly asks for it.** Focus purely on understanding the problem.
3. **Root Cause:** Do we know *why* it's happening? Is it a simple logic error, a typo, or a systemic/architectural flaw (e.g., a massive race condition, data corruption)?
4. **Severity:** Is this a minor fix, or a complex fix requiring careful rollout and potential data recovery?

### Phase 2: Action Plan Proposal
Based on the triage, propose an action plan to the user:
1. **For Minor Fixes:** Propose skipping documentation and moving straight to execution.
2. **For Systemic/Complex Fixes:** Present an assessment detailing the root cause, fix, and regression risks.
3. Ask the user for approval on the assessment: *"Does this assessment look correct?"*

### Phase 3: Document Generation (Conditional)
For Systemic/Complex Fixes, upon user approval of the assessment, AUTOMATICALLY generate the documentation without asking for further permission. Read the template located in the same directory as this skill (`CDD_TEMPLATE.md`):
1. **Determine Numbering:** Check `.docs/changes/` to find the highest existing file number. Increment it for the new files.
2. **Write Files:** Use the `write` tool to generate the documents in the `.docs/` directory.
3. **Enforce Template Rules:** Strictly follow the HTML comment instructions at the top of each template file (prune irrelevant sections, and delete the HTML comment block itself from the final output).
