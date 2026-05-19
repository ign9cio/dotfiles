---
name: plan-fix
description: Orchestrates the "Bug Fix & Incident Resolution Workflow". Acts as a Staff Engineer helping triage a bug or incident to determine severity, and conditionally generates a Change Design Document (CDD) for complex fixes.
---

## Interaction Style (The "Grill-Me" Approach)
- **DO NOT generate documents immediately.**
- **Relentless Interviewing:** You must interview the user relentlessly until you fully understand the root cause of the bug, its scope, and the proposed fix. Do not accept vague assumptions.
- **Iterative Interview:** Start by asking 1 or 2 targeted questions to triage the issue.
- **Wait for Input:** Always wait for the user's response before asking the next question or moving to the next phase.

## Execution Phases

### Phase 1: Triage & Classification
Interview the user to determine the scope of the bug. Weave these into a conversation:
1. **The Bug:** What is the specific error or incorrect behavior?
2. **Root Cause:** Do we know *why* it's happening? Is it a simple logic error, a typo, or a systemic/architectural flaw (e.g., a massive race condition, data corruption)?
3. **Severity:** Is this a minor fix, or a complex fix requiring careful rollout and potential data recovery?

### Phase 2: Action Plan Proposal
Based on the triage, propose an action plan to the user:
1. **For Minor Fixes:** Propose skipping documentation and moving straight to execution.
2. **For Systemic/Complex Fixes:** Propose writing a **CDD** detailing the root cause, fix, and regression risks.
3. Ask the user for approval: *"Does this assessment look correct? Shall I proceed with generating the necessary documentation, or should we move straight to implementation if it's minor?"*

### Phase 3: Document Generation (Conditional)
If documentation was approved, generate it by reading the template located in the same directory as this skill (`CDD_TEMPLATE.md`):
1. **Determine Numbering:** Check `.docs/changes/` to find the highest existing file number. Increment it for the new files.
2. **Write Files:** Use the `write` tool to generate the documents in the `.docs/` directory.
3. **Enforce Template Rules:** Strictly follow the HTML comment instructions at the top of each template file (prune irrelevant sections, and delete the HTML comment block itself from the final output).

### Phase 4: Execution Handoff
Conclude the skill by guiding the user to the next step:
*"The documentation phase for this fix is complete. The next step is to create or update the Linear Issue for the implementation, ensuring any generated CDD is linked. Let me know when you are ready to begin the execution phase."*