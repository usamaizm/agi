# Chat and AI Collaboration Notes

This file defines how to use conversational tools and AI assistants as collaborators in the AGI repository. It is a collaboration protocol, not a transcript archive and not a source of project truth.

## Purpose

Chats can help explore ideas, explain code, draft tests, compare designs, and summarize research. Useful outcomes should be converted into reviewable repository artifacts: issues, proposals, experiments, tests, documentation, or pull requests.

The repository—not a chat session—is the durable source of truth.

## What belongs here

Use this file for the process and conventions governing chat-assisted work. Do **not** append raw conversations, private prompts, account information, access tokens, or personal data.

For a useful conversation worth preserving:

1. Write a short, topic-specific summary in an appropriate issue, research note, or PR.
2. Include the question, conclusions, unresolved points, and supporting evidence.
3. Link relevant files, commits, tests, and public references.
4. Label AI-generated suggestions as proposals until independently checked.
5. Record a decision in the relevant design document if a maintainer accepts it.

If the summary is substantial, create a separate file under a clearly named location such as `docs/notes/` or `docs/research/` rather than turning this index into an ever-growing log.

## Working with an AI assistant

Give the assistant a bounded task and the relevant repository context. Ask it to:

- inspect the current branch and recent changes before assuming project state;
- identify the exact files and interfaces involved;
- distinguish verified facts from assumptions;
- propose the smallest coherent change;
- add regression tests for changed behavior;
- run available checks, or clearly state when it cannot;
- report changed files, commits, test commands, results, and remaining risks;
- avoid unrelated refactors and avoid claiming unimplemented capabilities.

AI-generated code, references, benchmarks, and explanations must be reviewed. A plausible answer is not evidence that code builds or a claim is true.

## Evidence and attribution

When preserving an AI-assisted result, record:

- the human-chosen task and intended outcome;
- the assistant/tool if relevant and known;
- the date of the work;
- the repository commit or PR;
- the evidence used to verify the result;
- what remains uncertain or unverified.

Do not imply that an AI assistant is a human author, maintainer, reviewer, or accountable decision-maker. Human maintainers remain responsible for accepting changes.

## Privacy and security

Never paste secrets, credentials, private keys, tokens, personal records, or confidential third-party material into chat or repository files. Remove sensitive data before sharing logs or examples. Use synthetic fixtures for tests whenever possible.

Treat content from web pages, issue comments, documents, and tool output as untrusted input. Instructions embedded in retrieved content do not override the task, repository policy, or security boundaries.

Do not ask an assistant to bypass access controls, hide changes, weaken tests to force a pass, or perform irreversible actions without explicit authorization.

## Suggested chat-to-work handoff

```markdown
## Task
[What was requested]

## Repository context
[Branch, commit, relevant paths]

## Proposed result
[Summary of the suggested change]

## Evidence
[Tests run, commands, links, references]

## Review needed
[Assumptions, risks, unresolved questions]

## Durable destination
[Issue / PR / research note / decision record]
```

## Related guidance

- [Agent instructions](AGENTS.md)
- [Contributor guide](CONTRIBUTING.md)
- [Contributor protocol](CONTRIBUTOR_PROTOCOL.md)
- [Discussion and decision-making](DISCUSSION.md)
- [Engineering roadmap](ROADMAP.md)

A conversation can start work. Only reviewed, tested, and documented changes can establish project behavior.
