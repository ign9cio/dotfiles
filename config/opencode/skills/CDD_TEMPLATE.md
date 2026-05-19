<!-- 
INSTRUCTION FOR GENERATION:
- File Naming: Must follow the format `NNNN-short-description.md` (e.g., `0001-add-auth-flow.md`). Increment `NNNN` based on the highest existing number in the `.docs/changes/` directory.
- Content: This template is a structural guide. Every change is different. If a change has no Data Impact, API Impact, or specific Rollout Strategy, completely remove those sections. Keep the document focused only on the actual architectural delta. 
- Remove this comment block in the final document.
-->
# CDD: [Title of the Change]

**Date:** YYYY-MM-DD
**Status:** [Draft | Under Review | Approved | Implemented]
**Author(s):** [Name(s)]
**Related ADRs:** [Links to ADRs if this change requires fundamental architectural decisions]

## 1. Change Summary
*What is the change being introduced? Why is it necessary?*

## 2. Current Behavior
*How does the system behave today before this change?*

## 3. Proposed Behavior
*What is the architectural delta? How will the system behave after this change is fully rolled out?*

## 4. API & Interface Impact
*Will this change break existing contracts?*
* **Endpoints added/modified:**
* **Backward Compatibility Strategy:** (How do we ensure older clients don't break?)

## 5. Data Impact & Migration
*Does this change require schema updates or data backfills?*
* **Migration Plan:** (Steps to migrate the data safely)

## 6. Rollout & Rollback Strategy
*How will this change be deployed? (e.g., feature flag, dark launch, phased rollout).*
* **Rollback Plan:** (If things go wrong, how do we revert to the Current Behavior safely?)

## 7. Risks & Mitigation
*What are the operational risks (e.g., increased latency, potential race conditions) and how are they mitigated?*
