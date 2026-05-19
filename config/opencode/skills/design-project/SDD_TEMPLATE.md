<!-- 
INSTRUCTION FOR GENERATION:
- File Naming: Must follow the format `NNNN-short-description.md` (e.g., `0001-core-backend.md`). Increment `NNNN` based on the highest existing number in the `.docs/architecture/` directory.
- Content: This template is a structural guide. The architecture of different systems varies greatly. Omit any sections (e.g., Data Design, API Contracts) that are not applicable to the system being designed. 
- Remove this comment block in the final document.
-->
# System Design Document: [System Name]

**Date:** YYYY-MM-DD
**Status:** [Draft | Under Review | Approved]
**Author(s):** [Name(s)]

## 1. Overview and Goals
*What does this system do? What are its primary responsibilities and business goals? What is explicitly out of scope?*

## 2. High-Level Architecture
*Provide a high-level description of the system structure. Include diagrams (Mermaid, PlantUML, or link to external images) showing how this system interacts with users and other systems.*

## 3. Component Design
*Break down the system into its core components or services. What is the responsibility of each?*

## 4. Data Design
*How is data stored and managed?*
* **Database Choice(s):** (Link to ADRs if applicable)
* **Core Entities/Schema:** (High-level schema or ERD)

## 5. API Contracts & Interfaces
*How do clients or other services communicate with this system? (List primary gRPC, REST endpoints, GraphQL schemas, or event topics).*

## 6. Reliability & Performance
*What are the SLAs/SLOs? How does the system scale? How does it handle failures (e.g., retries, circuit breakers)?*

## 7. Security
*How are authentication and authorization handled? Are there any sensitive data compliance requirements (PII, PCI, etc.)?*

## 8. Deployment Topology
*Where and how is this system deployed? (e.g., Kubernetes cluster, AWS Lambda).*
