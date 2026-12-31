<img src="docs/logo.svg" width="96" alt="">

# viber-team

A desktop app where a team of AI agents does your work. You describe a task; an orchestrator creates the agents it needs, picks their skills, gives out the work, has it checked and reports back. The agents run on the coding agent you already have: [Claude Code](https://claude.com/claude-code), [Codex](https://github.com/openai/codex), or one of 17 others that speak the [Agent Client Protocol](https://agentclientprotocol.com), such as omp, Antigravity and Gemini CLI.

viber-team is written in [Blood](https://github.com/anomalyco/blood), without a web view.

![The canvas, dark](docs/canvas-dark.png)
![The chat, light](docs/chat-light.png)

**State:** early. On Linux the app has run a small team on real Claude Code; the other coding agents have been tried only through scripted stand-ins. The Windows program has been run in Wine, not yet on a real Windows computer.

## What it does

- **Canvas and chat:** see who talks to whom, talk to the orchestrator, or write `@dev` to reach one agent. Replies can hold charts and answer buttons.
- **Skills:** 41 skills come with the app, and the orchestrator picks from them. Your own go into `~/.viber-team/skills/<name>/SKILL.md` and win over one of the same name.
- **Board, tickets, artifacts, activity:** what is being done, what needs you, what was made, and what happened while you were away.
- **Artifacts in the window:** text, pages, pictures, PDF and Word files, each with its versions. Drag over a passage, there or in the chat, to comment on just that part. Text artifacts can be written out as PDF or Word.
- **Models from the agent itself:** Team Settings asks the coding agent which models and efforts it has, says when it still wants a sign-in, and lets you search and pick, for the orchestrator and for the others.
- **Coding agents and profiles:** a profile is a coding agent with its own sign-in, program, environment, model or effort. The orchestrator can give each agent another one. A vision model can look at pictures for agents that cannot.
- **Sign-ins:** passwords and 2FA secrets are kept encrypted. An agent asks the app to type one into the sign-in page of its site, and is not told it.
- **Meetings, schedules, reminders, webhooks:** agents meet in rounds, work starts at a set time, and a `POST` to an address on your computer wakes an agent.
- **Playbook and look-back:** the orchestrator keeps how the team works and improves it after work.
- **Contacts, milestones, projects, browser profiles, token usage, search in every team, export and import of a team.**
- **Notifications:** the system tells you when an agent needs you while the window is not in front. On Windows the app stays beside the clock when the window is closed; Team Settings turns that off.
- **Single agent:** work with one agent that has every skill.

A failed turn is tried again, and a usage limit is waited out.

## Build it

You need Blood 0.0.28, and at least one coding agent installed and signed in. Showing pages and writing PDFs also needs Chrome or Edge, and on Linux showing PDFs needs `pdftoppm`.

### Windows 10 or 11 (x86-64)

Blood calls its own Windows support experimental.

1. Install [LLVM](https://github.com/llvm/llvm-project/releases) (Clang 16 or newer, with `lld-link`) and the Visual Studio Build Tools with the C++ desktop workload and a Windows SDK.
2. Install Blood with its [installer](https://github.com/anomalyco/blood/blob/HEAD/docs/windows-bootstrap.md#install-it): `pwsh -File install.ps1 -Version 0.0.28`. Open a new window afterwards.
3. In this folder:

   ```powershell
   blood build -o viber-team.exe
   .\viber-team.exe
   ```

### Linux (x86-64)

Install Clang 19 or newer, a Vulkan driver, wgpu-native v29 and the development packages that [Blood's `ui`](https://github.com/anomalyco/blood/blob/HEAD/pkg/ui/README.md) names, and point `BLOOD_CC` at the wrapper described there. Then:

```sh
blood build -o viber-team
./viber-team
```

Keep the `skills` folder beside the program, or start it from this folder. `VIBER_DEMO=1` shows the app with made-up teams and starts no agents. `blood test` runs the tests.

## What to know before you use it

- Agents work in the project folder you choose and may edit files there. "Allow all" lets them run any command without asking, so use it only in a folder you can restore.
- Everything is kept in `~/.viber-team/state.json` on your computer. `VIBER_HOME` names another folder. Passwords, 2FA secrets and the vision model's key are encrypted there: on Windows with your Windows account, elsewhere with a key in a file beside it that only you can read. An agent that drives a browser profile could still read what the app typed into a page.
- The webhook listener answers only to this computer.

## Not there yet

Videos open in the system's own player instead of in the window. Typing Vietnamese with an input method such as Unikey is untested on Windows.

## Licence

viber-team is under the [MIT licence](LICENSE). Everything in `skills/` comes from other authors, also under MIT, and keeps [their own licences](skills/THIRD-PARTY-LICENSES.md).
