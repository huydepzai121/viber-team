---
name: cross-review
description: "Have a different model (Codex by default, or Claude Code or Antigravity) review work and argue the findings with you until it approves: code changes, commits or a branch; someone else's pull request; a written plan; or a technical question. Use before a commit or merge that matters, when the user asks for a cross review, a second opinion or another model's view, or names Codex, Claude or Antigravity as the reviewer."
---

# Cross review

A reviewer CLI from another model reads the work in its own session, you answer each finding by fixing it or disputing it with evidence, and the same reviewer checks again until it approves. `code-review` checks a diff against the repo's standards and its spec with your own sub-agents; this skill brings in a model that did not write the code.

## 1. Pick the kind

Read the kind's guide before you start: it says what goes in the input and what ends the review.

| Reviewing | `--skill` | Guide | On `next` |
| --- | --- | --- | --- |
| Your own uncommitted changes, commits or branch | `review-impl` | [guide](skills/review-impl/guide.md) | `respond`: [apply-rebut](protocol/apply-rebut.md) |
| A plan or spec file, before any code | `review-plan` | [guide](skills/review-plan/guide.md) | `respond`: [apply-rebut](protocol/apply-rebut.md) |
| A pull request or branch someone else wrote | `review-pr` | [guide](skills/review-pr/guide.md) | `cross_check`: [cross-analysis](protocol/cross-analysis.md) |
| A technical question or decision | `review-think` | [guide](skills/review-think/guide.md) | `cross_check`: [cross-analysis](protocol/cross-analysis.md) |

## 2. Start it

The runner is `scripts/review-runner.js` in this skill's folder. Call it by its full path, from the project's folder. It needs Node 22 or later and prints JSON.

```
node "<this skill's folder>/scripts/review-runner.js" begin --skill <skill> [--mode <mode>] --input <file|-> --working-dir "<project folder>"
```

The input is one markdown text with the guide's placeholders: `NAME: value` lines first, then one `## NAME` section per value of several lines. Leave out an optional placeholder to get its default.

**Reviewer.** Pass `--reviewer codex|claude|agy`, `--model` or `--effort` only when the user names one. Otherwise the runner takes `<project>/.cross-review/config.json`, then `~/.cross-review/config.json` (such as `{"reviewer": "claude"}`), then Codex. On the error `REVIEWER_NOT_FOUND`, start again with another of the three that is installed, one of a different model than yours first, and say in your report which one reviewed. When none is installed, or it is not signed in, say so and stop: a review by yourself is not a cross review.

**Access.** The reviewer runs commands with full access and no permission prompts, so that it can run tests; it is told not to change project files. After each round of a review, check with `git status --short` that it left nothing behind. Do not start a review of code you would not run on this computer.

## 3. Follow `next`

Call `wait <session_dir>` again until `next` is not `running`; each call returns within two minutes. Run every command of one review in the same sandbox: a process started outside one can look dead from inside.

- `respond` or `cross_check`: handle the round as the kind's protocol says, then `reply <session_dir> --input <file|->` and wait again.
- `done`: approved, or a stalemate (`next_reason` says which). Call `end <session_dir>`, then report.
- `ask_user`: the round has no verdict. Read `review.raw_markdown`, tell the user what the reviewer said, and ask how to go on.
- `stopped`: an error, a stall or a timeout. Call `end <session_dir>` once and report `next_reason` with any partial `review`; do not start a new review on your own. When the result has a `thread_id`, the same review can go on with `reply`, its scope values unchanged and `SESSION_CONTEXT` (`AGREED_POINTS` for `review-think`) saying that the turn was interrupted: offer that.

`status: completed` only means that the reviewer finished its turn.

"The user" here and in the guides is whoever gave you the work: in a team, ask and report to them the way your team does. Their latest word on running the review (stop, skip, go on, accept it as it is) wins over this skill and over the reviewer. An approval they give is reported as theirs, never as the reviewer's.

Sessions are kept in `<project>/.cross-review/`, which git ignores by itself.
