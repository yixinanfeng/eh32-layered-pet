"""Bounded, local tone cues. Never return text from a conversation."""
import re

# Keep indices in sync with the public clip enum in main/eh.h.
MOODS = {
    "smile": (0, "微笑"), "laugh": (1, "大笑"), "love": (2, "心动"),
    "sleepy": (3, "犯困"), "surprise": (4, "惊讶"), "thoughtful": (5, "思考"),
    "sad": (6, "委屈"), "angry": (7, "生气"), "wink": (8, "眨眼"),
    "neutral": (9, "平常"), "shy": (10, "害羞"), "starry": (11, "星星眼"),
    "pout": (12, "嘟嘴"), "giggle": (13, "偷笑"), "moved": (14, "感动"),
    "speechless": (15, "无语"), "disdain": (16, "嫌弃"), "afraid": (17, "害怕"),
    "hungry": (18, "馋嘴"),
}

# Expressions of the speaker's own attitude, rather than topic names.
SELF = r"我(?:也|都|真|真的|有点|有些|很|好|太|超|被你|开始|一下子|特别|非常|挺|突然|会|觉得|居然|已经){0,3}"
CUES = {
    "moved": r"好感动|太感动|感动得|" + SELF + r"感动|被你感动|破防了|好暖心|泪目|🥹|\bi(?:'m| am) (?:so )?touched\b",
    "shy": SELF + r"害羞|好害羞|都脸红|脸红了|夸得我|人家会不好意思|😳|\bblushing\b",
    "hungry": r"馋死我|" + SELF + r"馋了|好馋|馋嘴了|流口水|好想吃|我饿了|我也想吃|看饿了|🤤|\b(?:drooling|i'm starving)\b",
    "afraid": r"吓死我|吓了我|" + SELF + r"害怕|好害怕|好吓人|太可怕|😱|😨|\bi'm (?:scared|terrified)\b",
    "speechless": SELF + r"无语|真无语|无言以对|说不出话了|我竟无言|😶|\bi'm speechless\b",
    "disdain": SELF + r"嫌弃|好嫌弃|好恶心|太恶心|咦惹|🤢|🙄|\b(?:eww+|gross\b)",
    "angry": r"气死我|我生气了|太气人|好气啊|😡|🤬|\bi'm furious\b",
    "sad": SELF + r"难过|我好委屈|呜呜|😭|😢|\bi'm sad\b",
    "pout": r"^哼[~～]?$|我不理你了|我不开心|🥺",
    "love": r"我也喜欢你|我喜欢你|我爱你|心动了|好喜欢你|🥰|😍|❤️|\bi love you\b",
    "sleepy": r"我困了|好困|睁不开眼|打了个哈欠|😴|🥱|\bi'm sleepy\b",
    "starry": r"太厉害了|太棒了|好崇拜|太精彩|🤩|\bamazing\b",
    "surprise": r"没想到[你我它这还竟]|居然还有|天哪|天呐|^哇$|😮|😲|\bwow\b",
    "laugh": r"哈{2,}|笑死我|笑出声|😂|🤣|\b(?:ha){2,}\b",
    "giggle": r"嘿嘿|嘻嘻|偷偷笑|🤭|\bhehe\b",
    "wink": r"眨眨眼|保密哦|懂的都懂|😉",
    "thoughtful": r"让我想想|我得想想|我再琢磨|🤔|\blet me think\b",
    "smile": r"好开心|太好了|很高兴|搞定了|真不错|谢谢你|😊|😄|\b(?:glad to help|thank you)\b",
}
PATTERNS = {key: re.compile(value) for key, value in CUES.items()}
QUOTED = re.compile(
    r"```[\s\S]*?(?:```|$)|~~~[\s\S]*?(?:~~~|$)|`[^`\n]*`|"
    r"(?m:^[ \t]*>[^\n]*)|“[^”\n]*”|「[^」\n]*」|‘[^’\n]*’|\"[^\"\n]*\"|https?://\S+"
)
NEGATED = re.compile(r"(?:没有|没|不|别|并非|不用|无须|\bnot\b|n't\b).{0,6}$")
META = re.compile(r"表情|动画|关键词|示例|代码|翻译|台词|这句话|假如|如果|你说|他说|她说|\b(?:example|translate|emoji)\b")


def clean(text):
    if not isinstance(text, str):
        return ""
    return QUOTED.sub(" ", text[:8192]).lower().replace("’", "'").strip()


def choose(reply, message=""):
    """Prefer explicit reactions, then short conversational cues, else neutral."""
    text = clean(reply)
    if not text:
        return "done"
    # Recent clauses win ties. Specific feelings outrank pleasantries and laughter.
    best = 0
    mood = None
    for part in re.split(r"[，,。！!？?；;\n]+|但是|不过|可是|\bbut\b", text):
        if not part.strip() or META.search(part):
            continue
        for key, pattern in PATTERNS.items():
            match = pattern.search(part)
            if not match or NEGATED.search(part[:match.start()]):
                continue
            weight = 1 if key == "smile" else 2 if key in ("laugh", "giggle", "wink") else 3
            if weight >= best:
                best, mood = weight, key
            break

    # Use the user's tone only to disambiguate a short acknowledgement.
    if best <= 1 and len(text) <= 100 and not META.search(text):
        user = clean(message)
        if len(user) <= 80 and not META.search(user) and not re.search(r"不|没|别|\bnot\b", user):
            if re.search(r"你.{0,4}(?:可爱|漂亮|好看)|夸夸你|you're cute", user) and re.search(
                    r"谢谢|过奖|哪有|thanks", text):
                return "mood_shy"
            if re.search(r"给你.{0,6}(?:饭|吃|蛋糕)|请你吃", user) and re.search(
                    r"好呀|好啊|谢谢|开动", text):
                return "mood_hungry"
    return "mood_" + mood if mood else "done"


def research_reaction(reply):
    """Only the reply after a search can indicate a discovery, not tool success."""
    text = clean(reply)
    if re.search(r"(?:没有|没能|没|未能|未)(?:查到|找到)|不(?:太)?确定|无法确认|需要澄清|有点疑惑|"
                 r"\b(?:not sure|couldn.t find|didn.t find|no results)\b", text):
        return "question"
    for clause in re.split(r"[，,。！!？?；;\n]+", text):
        if META.search(clause) or re.search(r"不确定|未找到|能否|是否|假设|了吗|了么|\b(?:not|if|never)\b", clause):
            continue
        if re.search(r"^(?:[ *#-]*)(?:我|终于|已经|总算|这次|刚|还真){0,5}"
                     r"(?:查到了|找到了|查到的|找到答案|答案是|查证结果|根据.{0,10}资料[显示可知]|"
                     r"i (?:found|confirmed)\b|the answer is\b)", clause):
            return "found"
    return "question" if re.search(r"[?？][!！]*$", text) else None
