# Security Policy

## Supported Versions

See https://github.com/pganalyze/libpg_query#versions

## What we consider a vulnerability

libpg_query is intended to be safe to call with untrusted SQL text. The trust boundary is the query string, not the parse tree. See the [Security section of the README](README.md#security) for background.

**In scope:** Memory safety issues (out-of-bounds reads or writes, use-after-free, crashes and similar) that can be triggered by passing a crafted query string to a function that takes SQL text, using the library as documented.

**Not a vulnerability:** Issues that require passing the deparser (`pg_query_deparse_protobuf` and `pg_query_deparse_protobuf_opts`) a parse tree that libpg_query would not itself produce for any query string. This includes trees with a node of an unexpected type, a list of an unexpected length, a missing required child, or a hand-crafted or corrupted Protobuf message. Parse trees are expected to come from libpg_query and to be modified only by trusted code, the same way a C program is expected to pass valid pointers to a library.

**Also not a vulnerability:** Incorrect output without a memory safety issue. For example, the deparser returning SQL that differs from the query that was parsed (such as an identifier that is missing its quotes), or a wrong fingerprint or normalized query. The output of libpg_query is not a security boundary: if you execute deparsed SQL, or make a security decision based on a result, validate the text you actually execute.

We still want to hear about both kinds of issues, and are happy to accept fixes. Please report them as regular [GitHub issues](https://github.com/pganalyze/libpg_query/issues) or pull requests. We handle them as bugs, and do not issue security advisories or request CVEs for them.

The same applies to the language bindings maintained by pganalyze ([pg_query](https://github.com/pganalyze/pg_query) for Ruby, [pg_query_go](https://github.com/pganalyze/pg_query_go) and [pg_query.rs](https://github.com/pganalyze/pg_query.rs)).

If a query string causes libpg_query to produce a parse tree that then causes a memory safety issue in the deparser, with no modification of the tree in between, that is in scope.

## Reporting a Vulnerability

Please report vulnerabilities privately by email to security@pganalyze.com.

We recommend encrypting your message using PGP for the pganalyze key, as documented on the [pganalyze security page](https://pganalyze.com/security).

Reports are most useful when they include the affected version or commit, and a query string that reproduces the issue.

Note the pganalyze [bug bounty program](https://pganalyze.com/security/bug-bounty-program) extends to libpg_query and related libraries if the bugs are exploitable, or can reasonably be deemed to be exploitable, in the context of the pganalyze application. If in doubt, reach out to security@pganalyze.com and we'd be happy to review and confirm, or provide a test account to confirm. 
