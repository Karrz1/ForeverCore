"""Offline tests for the opt-in bot chat voice settings (stdlib only, no model calls)."""

import argparse
import copy
import hashlib
import importlib.util
import json
import os
import random
import tempfile
import time
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.environ.get("BOT_BRIDGE_PROGRAM") or os.path.join(HERE, "bot_bridge_ollama.py")
_spec = importlib.util.spec_from_file_location("bot_bridge_ollama_under_test", PROGRAM)
b = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(b)

DEFAULT_RULE_HASHES = {
    (False, False): "96f19bdd4eced51068832136e0d92a9b2dc82f38d9f582edb8a693c96b0b4313",
    (False, True): "578ed9fb2b549bfe911ee2231cd7d06c73155b386335dd62209be78235e9a290",
    (True, False): "1988419a70b455792fa9a539fa2e8eed1bb2b9351385fbb22b945c7a286281d5",
    (True, True): "9a8745013f883ec8ef1757b2195c36312ec3683ce30b11a9a0628e4b4f6f8edf",
}


class StubApi:
    def __init__(self, say="Well met, traveler.", mood=0, remember=""):
        self.data = {"say": say, "mood": mood, "remember": remember}
        self.timeout = 5
        self.avg_s = 0.1
        self.calls = []

    def check(self):
        return True

    def chat(self, system, user, timeout=None):
        self.calls.append((system, user, timeout))
        return json.dumps(self.data)


def persona(style="lower", typo_pct=100):
    return {
        "temper": "joker",
        "temper_text": "jokes around, teases people",
        "style": style,
        "style_text": dict(b.STYLES)[style],
        "chatty": "normal",
        "typo_pct": typo_pct,
    }


def write_mind(folder, bot, persona_data, opinions=None, memories=None):
    path = os.path.join(folder, bot + ".json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump({"persona": persona_data, "opinions": opinions or {}, "memories": memories or []}, f)
    return path


def chat_event(sub, **changes):
    event = {
        "id": 41, "_seen": time.time(), "_folder": sub, "bot": "Alys", "from": "Paladem",
        "from_is_owner": False, "from_is_bot": 0, "text": "hello", "swearing": 0,
        "prompt": "FACTS_MARKER: Alys is a level 8 human Mage in Elwynn Forest.",
        "zone": "Elwynn Forest", "level": 8, "race": "human", "class": "Mage",
        "can": [], "near": [], "spells": [], "carry": "", "social": "", "locale": "enUS",
        "time_of_day": "night", "weather": "clear",
    }
    event.update(changes)
    return event


def talk_event(sub, **changes):
    event = {
        "id": 51, "_seen": time.time(), "_folder": sub, "bot": "Alys", "level": 8, "race": "human",
        "class": "Mage", "scene": "You are in Elwynn Forest. Write one post in General.", "weather": "clear",
        "time_of_day": "night", "locale": "enUS", "talk": "", "swearing": 0, "channel": "general",
        "keep": "",
    }
    event.update(changes)
    return event


class BridgeChatTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.folder = os.path.join(self.tmp.name, "BotBridge")
        self.program = os.path.join(self.tmp.name, "program")
        self.minds_dir = os.path.join(self.folder, "minds")
        os.makedirs(self.minds_dir)
        os.makedirs(self.program)
        self.replies = []
        self.logs = []
        self.old_write_reply = b.write_reply
        self.old_log = b.log
        b.write_reply = lambda folder, reply: self.replies.append(reply)
        b.log = lambda *args: self.logs.append(" ".join(str(x) for x in args))
        with b.history_lock:
            b.history.clear()
        b.player_russian.clear()

    def tearDown(self):
        b.write_reply = self.old_write_reply
        b.log = self.old_log

    def opts(self, chat_style=None, no_typos=False, **extra):
        return argparse.Namespace(no_swearing=True, no_typing_delay=True, chat_style=chat_style,
                                  no_typos=no_typos, **extra)

    def test_default_static_rules_hashes_unchanged(self):
        for (actions_on, swearing), digest in DEFAULT_RULE_HASHES.items():
            text = b.static_rules(actions_on, swearing)
            self.assertEqual(text, b.static_rules(actions_on, swearing, False))
            if not os.environ.get("BOT_BRIDGE_PROGRAM"):
                self.assertEqual(hashlib.sha256(text.encode()).hexdigest(), digest, (actions_on, swearing))

    def test_grounded_static_rules_replaces_roleplay_ban_only(self):
        text = b.static_rules(False, False, grounded=True)
        self.assertNotIn("no roleplay speeches", text)
        self.assertIn("no speeches", text)
        self.assertIn("one short line, usually under 15 words", text)
        self.assertIn("no emojis", text)
        self.assertIn("no *actions*", text)
        self.assertIn("Never say or hint that you are a bot", text)

    def test_effective_persona_grounded_and_typos_off(self):
        stored = persona("lazy", 100)
        grounded = b.effective_persona(stored, "grounded", False)
        self.assertEqual(grounded["style"], "proper")
        self.assertEqual(grounded["style_text"], b.GROUNDED_STYLE_TEXT)
        self.assertEqual(grounded["typo_pct"], 0)
        self.assertEqual(stored, persona("lazy", 100))
        clean = b.effective_persona(stored, "default", True)
        self.assertEqual(clean["style"], "lazy")
        self.assertEqual(clean["style_text"], dict(b.STYLES)["lazy"])
        self.assertEqual(clean["typo_pct"], 0)
        self.assertEqual(b.effective_persona(stored), stored)

    def test_human_touch_default_still_transforms_and_swaps_letters(self):
        swapped = b.human_touch("Mount", {"style": "proper", "typo_pct": 100}, random.Random(1))
        self.assertIn(swapped.lower(), ("muont", "monut"))
        kept = b.human_touch("Mount", {"style": "proper", "typo_pct": 100}, random.Random(1), keep="Mount")
        self.assertEqual(kept, "Mount")
        self.assertEqual(b.human_touch("Well met.", {"style": "lower", "typo_pct": 0}, random.Random(0)),
                         "well met")
        self.assertEqual(b.human_touch("Well met.", {"style": "lazy", "typo_pct": 0}, random.Random(0)),
                         "well met")
        self.assertEqual(b.human_touch("WTB Linen Cloth.", {"style": "lower", "typo_pct": 0}, random.Random(0)),
                         "WTB Linen Cloth")

    def test_human_touch_effective_grounded_is_clean_and_typos_off_only_skips_swap(self):
        stored = persona("lazy", 100)
        grounded = b.effective_persona(stored, "grounded", True)
        text = "Mount up, friend."
        self.assertEqual(b.human_touch(text, grounded, random.Random(99)), text)
        clean = b.effective_persona(stored, "default", True)
        out = b.human_touch(text, clean, random.Random(99))
        self.assertEqual(out, "mount up, friend")
        self.assertEqual(b.human_touch("Mount", {"style": "proper", "typo_pct": 100},
                                       random.Random(1), keep="Mount"), "Mount")

    def _chat(self, *lines):
        with open(os.path.join(self.folder, "chat.txt"), "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")

    def _program_chat(self, *lines):
        with open(os.path.join(self.program, "chat.txt"), "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")

    def test_read_chat_settings_defaults_and_missing_opts_attrs(self):
        self.assertEqual(b.read_chat_settings(self.folder, argparse.Namespace(), self.program),
                         ("default", False))
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("default", False))

    def test_read_chat_settings_file_precedence_and_fallthrough(self):
        self._program_chat("chat_style = grounded", "typos = off")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("grounded", True))
        self._chat("chat_style = default")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("default", True))
        self._chat("chat_style =", "typos =")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("grounded", True))

    def test_read_chat_settings_cli_wins_and_grounded_forces_typos_off(self):
        self._chat("chat_style = grounded", "typos = on")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("grounded", True))
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(chat_style="default"), self.program),
                         ("default", False))
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(no_typos=True), self.program),
                         ("grounded", True))
        self._chat("chat_style = default", "typos = on")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(no_typos=True), self.program),
                         ("default", True))
        self._chat("chat_style = default", "typos = off")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(chat_style="grounded"), self.program),
                         ("grounded", True))

    def test_read_chat_settings_syntax_comments_quotes_case_and_invalid(self):
        self._chat("# comment", "unknown = yes", "", 'CHAT_STYLE = "Grounded"  # trailing', 'TYPOS = "OFF"')
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("grounded", True))
        self._program_chat("chat_style = grounded", "typos = off")
        self._chat("chat_style = fancy")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("default", True))
        self.assertTrue(any("not default or grounded" in line for line in self.logs))
        self._program_chat("chat_style =", "typos =")
        self._chat("typos = maybe")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("default", False))
        self.assertTrue(any("not on or off" in line for line in self.logs))

    def test_read_chat_settings_invalid_encoding_warns_and_falls_back(self):
        with open(os.path.join(self.folder, "chat.txt"), "wb") as f:
            f.write(b"chat_style = grounded # \xff\xfe\n")
        self.assertEqual(b.read_chat_settings(self.folder, self.opts(), self.program), ("default", False))
        self.assertTrue(any("could not read" in line for line in self.logs))

    def test_default_build_prompt_uses_stored_persona_and_grounded_uses_preset(self):
        old = persona("lazy", 100)
        write_mind(self.minds_dir, "Alys", old)
        minds = b.Minds(self.minds_dir)
        event = chat_event(self.folder, prompt="FACTS_MARKER")
        default_system, default_user = b.build_prompt(event, False, minds, False)
        self.assertIn(dict(b.STYLES)["lazy"], default_system)
        self.assertNotIn(b.GROUNDED_VOICE, default_system)
        self.assertNotIn(b.GROUNDED_STYLE_TEXT, default_system)
        self.assertIn("no roleplay speeches", default_system)
        self.assertIn("FACTS_MARKER", default_system)
        self.assertIn("hello", default_user)

        grounded_system, _ = b.build_prompt(event, False, minds, False, "grounded")
        self.assertIn(b.GROUNDED_VOICE, grounded_system)
        self.assertIn("How you write: " + b.GROUNDED_STYLE_TEXT, grounded_system)
        self.assertNotIn(dict(b.STYLES)["lazy"], grounded_system)
        self.assertNotIn("no roleplay speeches", grounded_system)
        self.assertIn("jokes around, teases people", grounded_system)
        self.assertIn("FACTS_MARKER", grounded_system)
        self.assertEqual(minds.get("Alys")["persona"], old)

    def test_russian_language_rule_survives_grounded(self):
        write_mind(self.minds_dir, "Alys", persona("proper", 0))
        minds = b.Minds(self.minds_dir)
        event = chat_event(self.folder, text="привет, как дела?")
        system, user = b.build_prompt(event, False, minds, False, "grounded")
        self.assertIn(b.language_line(True), system)
        self.assertIn(b.GROUNDED_VOICE, system)
        self.assertIn("Answer in Russian", user)

    def test_answer_default_compat_and_grounded_integration(self):
        write_mind(self.minds_dir, "Alys", persona("lower", 0))
        minds = b.Minds(self.minds_dir)
        api = StubApi("Well met, traveler.")
        event = chat_event(self.folder)
        b.answer(event, api, False, minds, argparse.Namespace(no_swearing=True, no_typing_delay=True, workers=1))
        self.assertEqual(self.replies[-1]["say"], "well met, traveler")
        self.assertIn("no roleplay speeches", api.calls[-1][0])

        event = chat_event(self.folder, id=42)
        b.answer(event, api, False, minds, self.opts(chat_style="grounded"))
        self.assertEqual(self.replies[-1]["say"], "Well met, traveler.")
        self.assertIn(b.GROUNDED_VOICE, api.calls[-1][0])
        self.assertIn("How you write: " + b.GROUNDED_STYLE_TEXT, api.calls[-1][0])

    def test_answer_talk_default_and_grounded_prompt_and_reply(self):
        old = persona("lower", 0)
        write_mind(self.minds_dir, "Alys", old)
        minds = b.Minds(self.minds_dir)
        api = StubApi("Well met, traveler.")

        b.answer_talk(talk_event(self.folder, id=61), api, minds, self.opts())
        self.assertEqual(self.replies[-1]["say"], "well met, traveler")
        default_system = api.calls[-1][0]
        self.assertIn("no roleplay speeches", default_system)
        self.assertNotIn(b.GROUNDED_VOICE, default_system)

        b.answer_talk(talk_event(self.folder, id=62), api, minds, self.opts(chat_style="grounded"))
        self.assertEqual(self.replies[-1]["say"], "Well met, traveler.")
        self.assertEqual(self.replies[-1]["channel"], "general")
        grounded_system = api.calls[-1][0]
        self.assertIn(b.GROUNDED_VOICE, grounded_system)
        self.assertIn("How you write: " + b.GROUNDED_STYLE_TEXT, grounded_system)
        self.assertNotIn("no roleplay speeches", grounded_system)
        self.assertNotIn(dict(b.STYLES)["lower"], grounded_system)
        self.assertIn("You are in Elwynn Forest. Write one post in General.", grounded_system)
        self.assertEqual(minds.get("Alys")["persona"], old)

    def test_answer_talk_grounded_keeps_item_names(self):
        write_mind(self.minds_dir, "Alys", persona("lazy", 100))
        minds = b.Minds(self.minds_dir)
        api = StubApi("Selling Raw Brilliant Smallfish x2.")
        b.answer_talk(talk_event(self.folder, id=63, keep="Raw Brilliant Smallfish"),
                      api, minds, self.opts(chat_style="grounded"))
        self.assertEqual(self.replies[-1]["say"], "Selling Raw Brilliant Smallfish x2.")

    def test_persona_memories_and_opinions_survive_grounded_answer(self):
        old = persona("lazy", 100)
        opinions = {"Paladem": {"score": 0.4, "met": 2, "last": 123, "why": "quested together"}}
        memories = [{"text": "We cleared Deadmines.", "about": "Paladem", "weight": 0.8, "t": time.time() - 100}]
        path = write_mind(self.minds_dir, "Adeata", old, opinions, memories)
        minds = b.Minds(self.minds_dir)
        api = StubApi("Aye, well met.", mood=0, remember="likes fishing")
        event = chat_event(self.folder, id=71, bot="Adeata")
        b.answer(event, api, False, minds, self.opts(chat_style="grounded"))
        self.assertEqual(self.replies[-1]["say"], "Aye, well met.")
        with open(path, encoding="utf-8") as f:
            saved = json.load(f)
        self.assertEqual(saved["persona"], old)
        self.assertEqual(saved["opinions"]["Paladem"]["why"], "quested together")
        self.assertIn("We cleared Deadmines.", [m["text"] for m in saved["memories"]])
        self.assertTrue(any(m["text"].endswith("likes fishing") for m in saved["memories"]))

        fresh = b.Minds(self.minds_dir)
        restored = fresh.get("Adeata")["persona"]
        self.assertEqual(restored, old)
        self.assertEqual(b.effective_persona(restored), old)

    def test_build_prompt_quests_show_progress_and_ready_state(self):
        write_mind(self.minds_dir, "Alys", persona("proper", 0))
        minds = b.Minds(self.minds_dir)
        event = chat_event(
            self.folder,
            quest={"id": 46, "name": "Bounty on Murlocs"},
            quests=[
                {"id": 46, "name": "Bounty on Murlocs", "level": 18, "ready": False,
                 "objectives": [{"progress": 6, "amount": 8, "name": "Torn Murloc Fin"}]},
                {"id": 147, "name": "Manhunt", "level": 14, "ready": True, "objectives": []},
            ],
        )
        _, user = b.build_prompt(event, False, minds, False)
        self.assertIn("YOUR QUESTS", user)
        self.assertIn("Manhunt (id 147): ready to turn in", user)
        self.assertIn("Bounty on Murlocs (id 46): 6/8 Torn Murloc Fin, not ready", user)
        self.assertLess(user.index("Manhunt (id 147)"), user.index("Bounty on Murlocs (id 46)"))
        self.assertNotIn("Your quest:", user)
        self.assertNotIn("One quest in your log is", user)

    def test_build_prompt_legacy_single_quest_is_neutral(self):
        write_mind(self.minds_dir, "Alys", persona("proper", 0))
        minds = b.Minds(self.minds_dir)
        event = chat_event(self.folder, quest={"id": 147, "name": "Manhunt"})
        _, user = b.build_prompt(event, False, minds, False)
        self.assertIn("One quest in your log is Manhunt.", user)
        self.assertNotIn("Your quest:", user)

    def test_build_prompt_quests_are_bounded(self):
        write_mind(self.minds_dir, "Alys", persona("proper", 0))
        minds = b.Minds(self.minds_dir)
        quests = [{"id": i, "name": "Quest %d" % i, "ready": i == 10, "objectives": []} for i in range(1, 11)]
        event = chat_event(self.folder, quests=quests)
        _, user = b.build_prompt(event, False, minds, False)
        self.assertIn("Quest 10 (id 10): ready to turn in", user)
        self.assertIn("Quest 1 (id 1): in progress, not ready", user)
        self.assertNotIn("Quest 9 (id 9)", user)
        self.assertIn("(+2 more quests: 0 ready, 2 incomplete)", user)

    def test_clean_action_resolves_and_validates_quests(self):
        event = chat_event(
            self.folder, can=["turn_in", "share_quest"], text="turn in Bounty on Murlocs",
            quests=[{"id": 46, "name": "Bounty on Murlocs", "ready": False, "objectives": []},
                    {"id": 147, "name": "Manhunt", "ready": True, "objectives": []}],
        )
        self.assertEqual(b.clean_action({"do": "turn_in", "quest_name": "Bounty on Murlocs"}, event),
                         {"do": "turn_in", "quest": 46})
        self.assertEqual(b.clean_action({"do": "turn_in", "quest": "Manhunt"}, event),
                         {"do": "turn_in", "quest": 147})
        self.assertEqual(b.clean_action({"do": "turn_in"}, event), {"do": "turn_in", "quest": 46})
        self.assertEqual(b.clean_action({"do": "turn_in", "quest": 147}, event),
                         {"do": "turn_in", "quest": 147})
        self.assertEqual(b.clean_action({"do": "share_quest", "quest_name": "Manhunt"}, event),
                         {"do": "share_quest", "quest": 147})
        self.assertEqual(b.clean_action({"do": "turn_in"}, dict(event, text="turn in |Hquest:46:0|h[thing]|h")),
                         {"do": "turn_in", "quest": 46})
        why = []
        self.assertEqual(b.clean_action({"do": "turn_in", "quest": 999}, event, why), {})
        self.assertIn("no quest with id 999", why[-1])
        why = []
        self.assertEqual(b.clean_action({"do": "turn_in", "quest_name": "Missing"}, event, why), {})
        self.assertIn("no quest named", why[-1])
        bare = chat_event(self.folder, can=["turn_in"], text="turn in")
        self.assertEqual(b.clean_action({"do": "turn_in"}, bare), {"do": "turn_in"})

    def test_note_action_result_enters_next_prompt_for_quest_actions(self):
        write_mind(self.minds_dir, "Alys", persona("proper", 0))
        minds = b.Minds(self.minds_dir)
        event = chat_event(self.folder)
        b.note_action_result({"act": "turn_in", "bot": "Alys", "from": "Paladem", "ok": 0,
                              "why": "Bounty on Murlocs is not complete yet, 6/8 Torn Murloc Fin."})
        _, user = b.build_prompt(event, False, minds, False)
        self.assertIn("(turn_in result: Bounty on Murlocs is not complete yet, 6/8 Torn Murloc Fin.)", user)
        b.note_action_result({"act": "follow", "bot": "Alys", "from": "Paladem", "ok": 1, "detail": "following"})
        b.note_action_result({"act": "turn_in", "bot": "Alys", "from": "SomeoneElse", "ok": 1,
                              "detail": "Handing in: Manhunt"})
        _, user = b.build_prompt(event, False, minds, False)
        self.assertNotIn("(follow result:", user)
        self.assertNotIn("SomeoneElse", user)

    def test_template_exists_with_empty_values(self):
        template = os.path.join(HERE, "bot_bridge_chat.txt")
        self.assertTrue(os.path.isfile(template), template)
        with open(template, encoding="utf-8") as f:
            text = f.read()
        self.assertIn("chat_style =", text)
        self.assertIn("typos =", text)
        self.assertIn("server\\BotBridge\\chat.txt", text)


if __name__ == "__main__":
    unittest.main()
