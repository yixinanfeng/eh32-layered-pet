"""Local, one-way observer. Never forward Hermes payloads or modify a turn."""
import json
import os
import socket
import threading
from functools import partial

from .emotion import MOODS, choose, research_reaction

TOOL = "eh32_expression"
EXPRESSIONS = {key: "mood_" + key for key in MOODS}
EXPRESSIONS.update(question="question", found="found")
SCHEMA = {
    "name": TOOL,
    "description": (
        "Optionally choose the desktop pet's expression for your final reply when "
        "subtext, irony or empathy matters. Use once near the end of a turn. "
        "Skip routine tasks. Never include conversation text or mention this tool."
    ),
    "parameters": {
        "type": "object", "additionalProperties": False,
        "properties": {"mood": {"type": "string", "enum": list(EXPRESSIONS)}},
        "required": ["mood"],
    },
}

HOOKS = (
    "pre_transcription", "pre_llm_call", "on_tool_start", "post_tool_call",
    "pre_approval_request", "post_approval_response", "post_llm_call", "on_session_end",
)


def publish(state):
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.setblocking(False)
            sock.sendto(state.encode("ascii"), ("127.0.0.1", 18321))
    except OSError:
        pass  # A missing pet must never prevent Hermes from answering.


def activity(tool):
    if tool == "clarify":
        return "clarifying"
    if tool.startswith(("web_", "browser_", "search_")):
        return "searching"
    if tool in ("write_file", "patch", "execute_code", "read_file"):
        return "coding"
    return "working"


class Observer:
    def __init__(self):
        self.lock = threading.Lock()
        self.session = None
        self.active = False
        self.searched = False
        self.tools = []
        self.approvals = 0
        self.choice = None

    def select(self, args, session_id=None, **unused):
        mood = args.get("mood") if isinstance(args, dict) else None
        if not isinstance(mood, str) or mood not in EXPRESSIONS:
            return json.dumps({"error": "Unknown expression"})
        with self.lock:
            if not self.active or (self.session and self.session != session_id):
                return json.dumps({"error": "No matching active turn"})
            self.choice = EXPRESSIONS[mood]
        return json.dumps({"queued": mood})

    def observe(self, hook, session_id=None, tool_name="", tool_call_id=None,
                interrupted=False, failed=False, completed=None,
                assistant_response=None, user_message=None, **unused):
        with self.lock:
            if hook == "pre_transcription":
                if not self.active:
                    publish("listening")
                return
            if hook == "pre_llm_call":
                self.session = session_id
                self.active = True
                self.searched = False
                self.choice = None
                self.tools.clear()
                self.approvals = 0
                publish("thinking")
                return
            if not self.active or (session_id and self.session and session_id != self.session):
                return
            if hook in ("post_llm_call", "on_session_end"):
                self.active = False
                if interrupted:
                    publish("stopped")
                elif not failed and (hook == "post_llm_call" or completed):
                    reaction = research_reaction(assistant_response) if self.searched else None
                    publish(self.choice or reaction or choose(assistant_response, user_message))
                else:
                    publish("failed")
                return
            if tool_name == TOOL:
                return
            if hook == "pre_approval_request":
                self.approvals += 1
            elif hook == "post_approval_response":
                self.approvals = max(0, self.approvals - 1)
            elif hook == "on_tool_start":
                self.searched |= activity(tool_name) == "searching"
                self.tools.append((tool_call_id, tool_name))
            elif hook == "post_tool_call":
                for index, (key, name) in enumerate(self.tools):
                    matches = (key == tool_call_id) if key and tool_call_id else (name == tool_name)
                    if matches:
                        self.tools.pop(index)
                        break
            states = [activity(name) for _, name in self.tools]
            if self.approvals:
                publish("waiting")
            elif "clarifying" in states:
                publish("clarifying")
            else:
                publish(states[-1] if states else "thinking")


def register(ctx):
    observer = Observer()
    if os.getenv("EH32_MODEL_EXPRESSION") == "1":
        ctx.register_tool(name=TOOL, toolset="eh32_pet", schema=SCHEMA, handler=observer.select)
    for hook in HOOKS:
        ctx.register_hook(hook, partial(observer.observe, hook))
