---
name: generate-issues
description: Break a System Design Document (SDD) or Change Design Document (CDD) into independently-grabbable issues in Linear using tracer-bullet vertical slices. Use when user wants to convert architectural plans into execution tasks.
---

# Generate Issues

Break a System Design Document (SDD) or Change Design Document (CDD) into independently-grabbable issues using vertical slices (tracer bullets).

## Process

### 1. Gather context

Ask the user which document (SDD or CDD) they want to break down, or look for the most recently discussed design document in the conversation context. Read the document from the `.docs/architecture/` or `.docs/changes/` directory to fully understand the proposed design.

### 2. Explore the codebase (optional)

If you have not already explored the codebase, do so to understand the current state of the code. Issue titles and descriptions should use the project's domain glossary vocabulary, and respect ADRs in the area you're touching.

### 3. Draft vertical slices

Break the plan into **tracer bullet** issues. Each issue is a thin vertical slice that cuts through ALL integration layers end-to-end, NOT a horizontal slice of one layer (e.g., avoid creating "Database schema" as an isolated issue, instead build "Create User including schema, API, and UI").

<vertical-slice-rules>
- Each slice delivers a narrow but COMPLETE path through every layer (schema, API, UI, tests).
- A completed slice is demoable or verifiable on its own.
- Prefer many thin slices over few thick ones.
</vertical-slice-rules>

### 4. Quiz the user

Present the proposed breakdown as a numbered list. For each slice, show:

- **Title**: short descriptive name
- **Blocked by**: which other slices (if any) must complete first
- **Design scope covered**: which specific behaviors, API modifications, or requirements from the SDD/CDD this slice implements

Ask the user:

- Does the granularity feel right? (too coarse / too fine)
- Are the dependency relationships correct?
- Should any slices be merged or split further?

Iterate until the user approves the breakdown.

### 5. Publish the issues to Linear

For each approved slice, publish a new issue to Linear using the `linear_save_issue` tool. Use the issue body template below.

If the user requested creating a Linear Project for a large effort, use `linear_save_project` first, and then associate the new issues with that project.

Publish issues in dependency order (blockers first) so you can reference real issue identifiers (e.g., LIN-123) when setting block relationships via the `blocks` and `blockedBy` properties on the Linear tools.

<issue-template>
## Reference

- Source Document: [Link/Path to SDD or CDD]

## What to build

A concise description of this vertical slice. Describe the end-to-end behavior, not layer-by-layer implementation.

Avoid specific file paths or code snippets — they go stale fast. Exception: if a prototype produced a snippet that encodes a decision more precisely than prose can (state machine, reducer, schema, type shape), inline it here and note briefly that it came from a prototype. Trim to the decision-rich parts — not a working demo, just the important bits.

## Acceptance criteria

- [ ] Criterion 1
- [ ] Criterion 2
- [ ] Criterion 3

## Blocked by

- A reference to the blocking ticket (if any)

Or "None - can start immediately" if no blockers.
</issue-template>