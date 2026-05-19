# Engineering Documentation Strategy & Workflow

## Purpose

This document defines the engineering documentation approach used for system architecture, project development, enhancements, and operational evolution.

The objective of this strategy is to:

- Maintain clear architectural knowledge over time
- Separate long-lived design documentation from implementation tasks
- Reduce ambiguity during development
- Preserve technical decision history
- Improve maintainability and onboarding
- Enable scalable project evolution
- Prevent architecture drift
- Standardize engineering communication

This approach is optimized for backend systems, distributed architectures, integration platforms, infrastructure projects, enterprise applications, and multi-service environments.

---

# Core Principles

## 1. Separate Decisions, Design, and Execution

Different types of engineering information evolve at different rates and should not live in the same document.

| Concern | Document Type | Location |
|---|---|---|
| Why a decision was made | ADR (Architecture Decision Record) | `.docs/adrs/` |
| How a system is designed | SDD (System Design Document) | `.docs/architecture/` |
| How an existing system changes | CDD (Change Design Document) | `.docs/changes/` |
| What must be implemented | Linear Issues/Projects | (Linear) |
| How the system is operated | Runbook | `.docs/runbooks/` |

## 2. Architecture Must Be Long-Lived

Architecture documentation should remain stable and authoritative. Implementation tasks and short-term discussions (Linear Issues) must not become the primary source of architectural knowledge.

## 3. Changes Must Be Explicit

Enhancements and fixes must document current behavior, proposed behavior, architectural impact, migration implications, and operational risks (via CDDs) to prevent undocumented architectural drift.

## 4. Issues Are Execution Units

Linear issues should remain scoped, actionable, measurable, and implementation-oriented. Issues should reference architecture documentation (.docs/) instead of embedding large design discussions within the issue body.

## 5. Operational Concerns Are First-Class

Reliability, observability, deployment, rollback, and failure handling are considered part of system design, not post-implementation concerns.

---

# Documentation Model

## Architecture Decision Records (ADR)
- **Purpose:** Record important architectural and technical decisions (context, chosen solution, alternatives, tradeoffs, consequences).
- **Scope:** Single decision.
- **Lifespan:** Permanent.

## System Design Documents (SDD)
- **Purpose:** Define the architecture and behavior of a complete system. Acts as the canonical technical blueprint.
- **Scope:** Entire system.
- **Lifespan:** Long.

## Change Design Documents (CDD)
- **Purpose:** Document modifications to existing systems (change summary, proposed change, API changes, rollout strategy). Focuses only on the change being introduced.
- **Scope:** Architectural delta.
- **Lifespan:** Medium/Long.

## Runbooks
- **Purpose:** Document operational procedures (incident response, deployments, rollbacks).

---

# Workflows

## 1. New Project Workflow

**Phase 1: Inception & Discovery**
Gather product requirements, business goals, and technical constraints.

**Phase 2: Architectural Foundations (ADRs)**
Identify core technical decisions (e.g., database selection, messaging protocol). Write an ADR for each major decision in `.docs/adrs/`.

**Phase 3: System Design (SDD)**
Synthesize requirements and ADRs into a cohesive architectural blueprint (data models, component responsibilities, etc.). Create a canonical System Design Document in `.docs/architecture/`.

**Phase 4: Project Initialization (Linear)**
Identify the correct context (team, workspace, etc) in Linear and create the new **Project**. Attach or link the primary SDD and relevant ADRs directly to the Linear Project's description or resources section to establish context.

**Phase 5: Execution Breakdown (Linear Issues)**
Break down the SDD into actionable, implementation-focused Linear Issues within the newly created Project. No architectural design should happen in this step.

**Phase 6: Operations (Runbooks)**
Document operational procedures as implementation progresses in `.docs/runbooks/`.

---

## 2. Change & Evolution Workflow
*Use this for adding new features, modifying existing behavior, or evolving the fundamental architecture (e.g., database migrations, splitting services).*

**Phase 1: Request & Triage**
A new requirement, enhancement, or structural bottleneck is identified.

**Phase 2: Architectural Decision (Conditional - ADR)**
If the change introduces a new core technology, paradigm shift, or significant architectural tradeoff (e.g., changing databases, introducing a message broker), evaluate alternatives and write an ADR in `.docs/adrs/` to record *what* the decision is and *why*. If the change relies on existing architectural patterns, skip this step.

**Phase 3: Change Design (CDD)**
Write a CDD detailing the current behavior, proposed changes, API modifications, data migration plans, and rollout strategy in `.docs/changes/`. If an ADR was written in Phase 2, link to it here.

**Phase 4: Linear Planning**
Create Linear Issues (or a Linear Project if the effort is large enough) linked directly to the CDD. Break down the CDD into execution-focused tasks.

**Phase 5: Execution & System Updates**
Implement the issues. Once complete:
- Update existing Runbooks if operational procedures changed.
- If the change was a significant architectural evolution (from Phase 2), update the canonical System Design Document (SDD) in `.docs/architecture/` to reflect the new reality.

---

## 3. Bug Fix & Incident Resolution Workflow
*Use this for resolving defects, prioritizing documentation based on the severity and complexity of the fix.*

**Phase 1: Triage & Classification**
Identify the bug and determine its scope. Assess whether it is a minor implementation error or a systemic/architectural flaw.

**Phase 2: Documentation (Conditional)**
*   **Minor Fixes:** Skip to Phase 3. No CDD is required for simple logic errors, typos, or isolated UI bugs.
*   **Systemic/Complex Fixes:** Write a CDD in `.docs/changes/` detailing the root cause, the proposed fix, regression risks, and any data migration needed to recover corrupted state.

**Phase 3: Linear Execution**
Create a Linear Issue (or update the existing bug report). If a CDD was created in Phase 2, link it directly in the issue body. Ensure the issue focuses purely on the execution of the fix.

**Phase 4: Execution & Operations (Runbooks)**
Implement the fix. Crucially, if this bug caused an incident or revealed a gap in observability, update the Runbooks in `.docs/runbooks/` with new alerting thresholds, troubleshooting steps, or recovery scripts.
