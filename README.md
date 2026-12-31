# viber-team

A desktop app where a team of AI agents does your work. You describe a task; an orchestrator creates the agents it needs, picks their skills, gives out the work, has it checked and reports back. The agents run on the coding agent you already have: [Claude Code](https://claude.com/claude-code) or [Codex](https://github.com/openai/codex).

viber-team is written in [Blood](https://github.com/anomalyco/blood), without a web view.

![The canvas, dark](docs/canvas-dark.png)
![The chat, light](docs/chat-light.png)

**State:** early. The app has been run on Linux with a scripted stand-in for the coding agent. It has not yet been run on Windows or with real agents.

## What it does

- **Canvas and chat:** see who talks to whom, talk to the orchestrator, or write `@dev` to reach one agent. Replies can hold charts and answer buttons.
- **Skills:** 41 skills come with the app, and the orchestrator picks from them. Your own go into `~/.viber-team/skills/<name>/SKILL.md` and win over one of the same name.
- **Board, tickets, artifacts, activity:** what is being done, what needs you, what was made (with versions and comments), and what happened while you were away.
- **Meetings, schedules, reminders, webhooks:** agents meet in rounds, work starts at a set time, and a `POST` to an address on your computer wakes an agent.
- **Playbook and look-back:** the orchestrator keeps how the team works and improves it after work.
- **Contacts, milestones, projects, accounts with 2FA codes, browser profiles, token usage, search in every team, export and import of a team.**
- **Single agent:** work with one agent that has every skill.

A failed turn is tried again, and a usage limit is waited out.

## Build it

You need Blood 0.0.28, and Claude Code or Codex installed and signed in.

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
- Everything is kept in `~/.viber-team/state.json` on your computer. `VIBER_HOME` names another folder. Passwords are never asked for, and a 2FA secret is held only until the app closes.
- The webhook listener answers only to this computer.

## Not there yet

System notifications and a tray icon on Windows, pictures as artifacts, comments on a selected passage, and coding agents other than Claude Code and Codex.

## Licence

viber-team is under the [MIT licence](LICENSE). Everything in `skills/` comes from other authors, also under MIT, and keeps [their own licences](skills/THIRD-PARTY-LICENSES.md).
