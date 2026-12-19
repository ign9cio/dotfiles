---
name: neon-postgres
description: Use for PostgreSQL on Neon, including SQL, DATABASE_URL, pooling, schema migrations, database branches, roles, backups, query performance, replication and compute settings.
---

# Neon Postgres

## Select the database

- Reuse the project's connection settings, driver, ORM and migration tooling. A supplied `DATABASE_URL` is enough for SQL work. Keep credentials out of output, logs and Git.
- For Neon administration, prefer the authenticated `neon` CLI. Check `.neon` or pass `--project-id` and `--branch` explicitly where supported. If the target is unclear, use `neon projects list` and `neon branches list --project-id <id>` to identify it. Confirm the branch, database and role before writes.
- With Neon MCP, pass the project ID explicitly on unscoped connections. Never provision a project or change a directory's context just to inspect a database.
- Use `neon psql` for interactive SQL. Check `SELECT current_database(), current_user;` and `SHOW search_path;` when diagnosing mismatches. Verify the branch separately against the Neon endpoint.

## Connections and access

- Use a pooled endpoint (`-pooler`) for normal application traffic. Reuse a small connection pool per process. Keep transactions on one client and release it promptly.
- Use a direct connection for migrations, `pg_dump`, `pg_restore`, logical replication, `LISTEN` and session state. Check `DATABASE_URL_UNPOOLED` if present. `neon connection-string` returns a secret; capture it privately.
- Preserve TLS verification and network restrictions. Use parameterized SQL and least-privilege roles. Specify `--access read_only` or `--access read_write` when creating application roles; the CLI default grants elevated privileges.

## Branches and migrations

1. Inspect the migration history and current schema. Use an isolated development branch for testing. `neon link` and `neon checkout` can overwrite local environment values; pass `--no-env-pull` to preserve them. Verify the migration connection actually points to the test branch.
2. Write a versioned migration. Check locks, existing data, backfill size and compatibility with deployed code. Test on representative data and verify constraints, indexes and application queries.
3. Review `neon diff <base-branch>` for schema changes. Check data separately. Apply the reviewed migration through the project's normal deployment process.
4. Before destructive changes, confirm the exact target and recovery plan. Check snapshots and the available restore window. Prefer restoring to a separate branch and verifying it before replacing live data.

## Diagnose performance and cost

- Start with `neon inspect db` subcommands: `locks`, `stalled-queries`, `outliers`, `table-sizes`, `unused-indexes` and `vacuum-stats`. Check permissions and required extensions if statistics are missing.
- Start with `EXPLAIN`. `EXPLAIN ANALYZE` executes the statement. Test expensive queries and writes in isolation. Match indexes to measured filters, joins and ordering; verify plans and results.
- For high transfer, select only needed columns, paginate and aggregate in SQL. For latency, distinguish cold starts, pool waits, locks and slow plans before changing compute size or autosuspend.
- Check replica lag for stale reads and replication slots for retained WAL. Route reads requiring immediate consistency to the primary.

Check `neon <command> --help` for installed flags and [Neon's documentation index](https://neon.com/docs/llms.txt) for current limits and supported Postgres extensions.
