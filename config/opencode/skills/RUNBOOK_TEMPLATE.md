<!-- 
INSTRUCTION FOR GENERATION:
- File Naming: Must follow the format `NNNN-short-description.md` (e.g., `0001-db-failover.md`). Increment `NNNN` based on the highest existing number in the `.docs/runbooks/` directory.
- Content: This template is a structural guide. Omit any sections that are not strictly necessary for executing the specific operational procedure safely. 
- Remove this comment block in the final document.
-->
# Runbook: [Procedure Name]

**System:** [Name of the system this applies to]
**Owner/Team:** [Team responsible for this system]
**Last Updated:** YYYY-MM-DD

## 1. Overview
*What is the purpose of this runbook? Under what circumstances should it be executed? (e.g., "Routine database backup", "Responding to High-Latency alerts on the Auth Service").*

## 2. Prerequisites
*What do you need before executing this?*
* Required Access / Permissions (e.g., AWS Admin, DB Read/Write)
* Required Tools (e.g., specific CLI tools, VPN access)

## 3. Step-by-Step Instructions
*Clear, numbered, and executable steps. Include exact CLI commands where possible.*
1. Do step one.
   ```bash
   command --flag
   ```
2. Check the output for `X`.
3. If `X` is true, do step three.

## 4. Troubleshooting & Common Failures
*What usually goes wrong during this procedure? How do you fix it?*
* **Failure A:** If command times out, check VPN connection.
* **Failure B:** ...
