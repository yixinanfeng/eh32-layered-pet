import json
import os
import unittest
from unittest.mock import patch

import eh32_pet
from bridge import Pet, STATES, serial_frame
from eh32_pet.emotion import MOODS, choose


class PluginTests(unittest.TestCase):
    def setUp(self):
        self.hooks = {}
        self.tool = None
        with patch.dict(os.environ, {"EH32_MODEL_EXPRESSION": "0"}):
            eh32_pet.register(self)
        self.assertIsNone(self.tool)
        mock = patch("eh32_pet.publish")
        self.send = mock.start()
        self.addCleanup(mock.stop)

    def register_hook(self, hook, callback):
        self.hooks[hook] = callback

    def register_tool(self, handler, **kwargs):
        self.tool = handler

    def event(self, hook, expected, **kwargs):
        self.send.reset_mock()
        self.assertIsNone(self.hooks[hook](**kwargs))
        if expected:
            self.send.assert_called_once_with(expected)
        else:
            self.send.assert_not_called()

    def test_parallel_tools_and_approval(self):
        self.event("pre_llm_call", "thinking", session_id="a", user_message="private")
        self.event("on_tool_start", "searching", tool_name="web_search", tool_call_id="1")
        self.event("pre_approval_request", "waiting", command="private")
        self.event("on_tool_start", "waiting", tool_name="patch", tool_call_id="2")
        self.event("post_approval_response", "coding")
        self.event("post_tool_call", "searching", tool_name="patch", tool_call_id="2")
        self.event("post_tool_call", "thinking", tool_name="web_search", result="private")
        self.event("post_llm_call", "done", assistant_response="private")
        self.event("on_session_end", None, completed=True)

    def test_search_reads_without_starting_idle(self):
        pet = Pet()
        pet.set("searching")
        self.assertEqual(pet.snapshot()["clip"], 24)
        self.assertEqual(serial_frame(pet.snapshot()), b"!25\n")
        pet.set("idle")
        self.assertEqual(pet.snapshot()["clip"], 20)
        self.assertEqual(serial_frame(pet.snapshot()), b"!24\n")

    def test_research_feedback(self):
        for reply, state in [
            ("我查到了，明天有雨。", "found"),
            ("I found the answer.", "found"),
            ("没有找到答案。", "question"),
            ("你说的是哪个城市？", "question"),
            ("你找到了吗？", "question"),
            ("查到了吗？", "question"),
            ("“我查到了”", "done"),
            ("正在进一步核实。", "done"),
        ]:
            with self.subTest(reply=reply):
                self.event("pre_llm_call", "thinking")
                self.event("on_tool_start", "searching", tool_name="web_search")
                self.event("post_tool_call", "thinking", tool_name="web_search")
                self.event("post_llm_call", state, assistant_response=reply)
        self.event("pre_llm_call", "thinking")
        self.event("on_tool_start", "clarifying", tool_name="clarify")
        self.event("pre_approval_request", "waiting")
        self.event("post_approval_response", "clarifying")
        self.event("post_tool_call", "thinking", tool_name="clarify")
        self.event("post_llm_call", "done", assistant_response="我查到了。")
        for name, clip in [("question", 25), ("found", 26)]:
            pet = Pet()
            pet.set(name)
            self.assertEqual(pet.snapshot()["clip"], clip)
            self.assertEqual(serial_frame(pet.snapshot()), f"!{clip+1}\n".encode())

    @patch("bridge.time.monotonic")
    def test_question_duration(self, clock):
        for state, expected in (("clarifying", "clarifying"), ("question", "ready"), ("found", "ready")):
            clock.return_value = 0
            pet = Pet()
            pet.set(state)
            clock.return_value = 6
            pet.tick()
            self.assertEqual(pet.snapshot()["state"], expected)

    def test_interrupt_and_failure(self):
        self.event("pre_transcription", "listening", file_path="private")
        self.event("pre_llm_call", "thinking", session_id="a")
        self.event("on_session_end", None, session_id="b", completed=True)
        self.event("on_session_end", "stopped", interrupted=True)
        self.event("pre_llm_call", "thinking")
        self.event("on_session_end", "failed", completed=True, failed=True)

    def test_tool_and_lifecycle(self):
        with patch.dict(os.environ, {"EH32_MODEL_EXPRESSION": "1"}):
            eh32_pet.register(self)
        self.event("pre_llm_call", "thinking", session_id="a")
        self.event("on_tool_start", None, tool_name=eh32_pet.TOOL)
        for mood, session in [("idle", "a"), ("smile", "b"), ([], "a")]:
            self.assertIn("error", json.loads(self.tool({"mood": mood}, session_id=session)))
        self.assertIn("queued", self.tool({"mood": "giggle"}, session_id="a"))
        self.event("post_tool_call", None, tool_name=eh32_pet.TOOL)
        self.event("post_llm_call", "mood_giggle", assistant_response="好感动")
        self.event("pre_llm_call", "thinking")
        self.event("post_llm_call", "mood_shy", user_message="你真可爱", assistant_response="谢谢你")
        self.event("pre_llm_call", "thinking")
        self.tool({"mood": "love"})
        self.event("on_session_end", "failed", failed=True)
        self.event("pre_llm_call", "thinking")
        self.tool({"mood": "laugh"})
        self.event("on_session_end", "stopped", interrupted=True)

    @patch("bridge.time.monotonic")
    def test_mood_timeout_and_new_turn(self, clock):
        clock.return_value = 0
        pet = Pet()
        pet.set("mood_hungry")
        self.assertEqual(pet.snapshot()["clip"], 18)
        clock.return_value = 5
        pet.tick()
        self.assertEqual(pet.snapshot()["state"], "ready")
        pet.set("mood_moved")
        pet.set("thinking")
        self.assertEqual(pet.snapshot()["clip"], 5)

    @patch("bridge.time.monotonic")
    def test_timeout_and_wake(self, clock):
        clock.return_value = 0
        pet = Pet()
        pet.set("unknown")
        self.assertEqual(pet.snapshot()["state"], "ready")
        clock.return_value = 61
        pet.tick()
        self.assertEqual(pet.snapshot()["state"], "idle")
        pet.set("thinking")
        self.assertEqual(pet.snapshot()["clip"], 5)
        clock.return_value = 362
        pet.tick()
        self.assertEqual(pet.snapshot()["state"], "ready")


class EmotionTests(unittest.TestCase):
    def test_all_clips(self):
        replies = [
            "搞定了！", "哈哈哈", "我也喜欢你", "我困了", "天哪！", "让我想想",
            "我很难过", "气死我了", "保密哦😉", "已收到文件。", "我有点害羞",
            "太厉害了！", "哼！", "嘿嘿", "谢谢你，我真的好感动", "我真无语",
            "咦惹，好恶心", "吓死我了", "看得我流口水了",
        ]
        self.assertEqual(len(replies), len(MOODS))
        for clip, reply in enumerate(replies):
            with self.subTest(reply=reply):
                state = choose(reply)
                self.assertEqual(STATES[state][0], clip)

    def test_context_and_priority(self):
        self.assertEqual(choose("谢谢你", "你真漂亮"), "mood_shy")
        self.assertEqual(choose("谢谢你", "给你一碗米饭"), "mood_hungry")
        self.assertEqual(choose("谢谢你", "你不可爱"), "mood_smile")
        self.assertEqual(choose("哈哈，吓死我了，不过我好感动"), "mood_moved")
        self.assertEqual(choose("I'm blushing!"), "mood_shy")
        self.assertEqual(choose("🤤"), "mood_hungry")

    def test_avoid_false_positives(self):
        for reply in [
            None, [], "我不害怕", "我没有被你感动", "我并不嫌弃", "我不觉得好恶心",
            "把害羞和馋嘴的动画换掉", "我已修改感动素材", "我知道你很难过",
            "“我好害羞”", "> 我好感动", "示例：我好感动", "`哈哈`",
            "```python\nprint('🤤')\n```", "I am not blushing", "你害怕吗？",
        ]:
            with self.subTest(reply=reply):
                self.assertEqual(choose(reply), "done")


if __name__ == "__main__":
    unittest.main()
