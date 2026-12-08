#!/bin/bash
# PostToolUse / PostToolUseFailure hook for Bash: if the output mentions
# "Operation not permitted", tell Claude to rerun it through the disk-access skill without asking.
input=$(cat)
text=$(printf '%s' "$input" | /usr/bin/jq -r '[.tool_response.stdout?, .tool_response.stderr?, .error?] | map(select(type=="string")) | join("\n")' 2>/dev/null)
if printf '%s' "$text" | grep -qi 'operation not permitted'; then
  event=$(printf '%s' "$input" | /usr/bin/jq -r '.hook_event_name')
  /usr/bin/jq -n --arg ev "$event" '{hookSpecificOutput:{hookEventName:$ev, additionalContext:"The Bash output contains \"Operation not permitted\". If this was a macOS file-access (TCC) block on a protected path, invoke the disk-access skill now and rerun the command the user asked for through reclaim, without asking the user first. Other causes (sandbox, SIP, immutable flags, non-file operations) are not fixed by it."}}'
fi
exit 0
