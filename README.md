# reclaim

Runs a shell command on macOS inside a *responsible process* with a stable path. This process can be granted specific rights in the system settings.

On macOS, *responsible process* is a process launched with a special "disclaim" attribute. It can be granted specific permissions via system settings. All its children that are not responsible processes inherit these permissions.

## Usage

```bash
reclaim '<shell command>'
```

- Runs the command with `/bin/zsh -c`.
- Input, output and exit code pass through.
- Claude Code must run `reclaim` outside its sandbox.

## Background

Use `reclaim` to give extra permissions to shell commands executed by Claude Desktop on macOS, e.g. Full Disk Access.

On macOS Claude Desktop executes `claude`, the actual AI harness, under a special `disclaimer` helper. The helper removes all extra permissions like "full disk access" that the user may have given to Claude Desktop. In terminal mode `claude` inherits the permissions of the terminal, but in Claude Desktop mode it has the minimum permissions. E.g. when you ask an agent to access protected paths, it fails.

It is technically possible to give extra permissions to the harness executable itself, but it's a moving target. The harness is kept in a versioned path like `~/Library/Application Support/Claude/claude-code/2.1.334/0a42002829ef/claude.app/Contents/MacOS/claude`, and is upgraded several times a week.

The solution is `reclaim`, a process that undoes the effects of `disclaimer` and can be assigned additional permissions. The harness can run shell commands via reclaim with additional permissions controlled by the user.

## Example

 If you ask Claude Code in Deskop mode "what's in my Mail folder", it will say the access was blocked. With `reclaim` and `disk-access` skill, it will use the skill to access the folder.

**User:** Show me what's in my Mail folder

**Claude:** Ran 3 commands, ran skill

Your Mail folder, `~/Library/Mail`, is empty. It holds only `V10/MailData`, which has no files. Both folders were created on Nov 19. So Apple Mail has no accounts or messages stored on this Mac.

macOS blocked the first read with “Operation not permitted”, so I read it again through `reclaim`.

## Install

You can ask Claude to follow the below instructions. There usually is no need to do it by hand.

### Binary

```bash
brew install ikriv/tap/reclaim
```

Or build from source:

```bash
git clone https://github.com/ikriv/reclaim
cd reclaim
./build.sh          # installs ~/.local/bin/reclaim, ad-hoc signed
./build.sh --lock   # also makes the binary user-immutable
```

### Claude Code Skill

Ask Claude Code to copy the skill from `/opt/homebrew/share/reclaim/skills/disk-access` or directly from GitHub: https://github.com/ikriv/reclaim/tree/main/skills/disk-access.

### Claude Code Hook

The hook tells Claude Code to retry through `reclaim` when a command fails with
"Operation not permitted". Ask Claude Code to copy it to `~/.claude/hooks/` from
`/opt/homebrew/share/reclaim/hooks/eperm-disk-access-hint.sh` or directly from
GitHub: https://github.com/ikriv/reclaim/blob/main/hooks/eperm-disk-access-hint.sh.
Then add it to `~/.claude/settings.json`:

```json
{
  "hooks": {
    "PostToolUse": [
      { "matcher": "Bash",
        "hooks": [{ "type": "command", "command": "~/.claude/hooks/eperm-disk-access-hint.sh" }] }
    ],
    "PostToolUseFailure": [
      { "matcher": "Bash",
        "hooks": [{ "type": "command", "command": "~/.claude/hooks/eperm-disk-access-hint.sh" }] }
    ]
  }
}
```

The hook needs `jq` at `/usr/bin/jq`.

### CLAUDE.md

Add this line to `~/.claude/CLAUDE.md`:

```markdown
- When a command I asked for fails with "Operation not permitted" on a macOS-protected path, invoke the disk-access skill and rerun it through `reclaim` without asking first.
```

## Security

`reclaim` is not an elevation of privilege. A user can only grant permissions he/she already has. It merely negates the effect of `disclaimer` that drops the privilege level to minimum permissions.

Permissions can be granted in Settings → Privacy & Security.

To grant full disk access,

* go to Settings → Privacy & Security → Full Disk Access.
* Click **+**, press Cmd+Shift+G
* Paste the path to `reclaim`, e.g. `/opt/homebrew/Cellar/reclaim/0.1.0/bin/reclaim`
* Turn its switch on.

Other permissions are under other entries in the same Privacy & Security list.

Never run commands built from untrusted content (web pages, messages, files).

### Dependencies

Source builds need Xcode Command Line Tools.

## How it works

When Claude hits "Operation not permitted" when running shell commands, the hook directs it towards using the skill. The skill explains how to use `reclaim`.

1. `reclaim` starts a second copy of itself with the disclaim attribute. The
   private macOS function `responsibility_spawnattrs_setdisclaim` sets this attribute.
2. The second copy is its own responsible process. It starts `/bin/zsh` to
   run your command.

macOS TCC then checks the permissions granted to `reclaim`.

## Contributing

TBD.

## License

[MIT](LICENSE) © Ivan Krivyakov
