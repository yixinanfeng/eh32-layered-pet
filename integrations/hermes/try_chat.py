"""Try the local classifier with synthetic dialogue, optionally with a running bridge."""
from bridge import STATES
from eh32_pet import publish
from eh32_pet.emotion import choose


def main():
    print("输入一轮对话试表情，用户栏可以留空。Ctrl+C 退出。")
    while True:
        try:
            message = input("用户 › ")
            reply = input("Hermes › ")
        except (EOFError, KeyboardInterrupt):
            print()
            return
        state = choose(reply, message)
        publish(state)
        clip, label, _ = STATES[state]
        print(f"桌宠 › {label if state != 'done' else '平常'}  ·  {clip:02d}")


if __name__ == "__main__":
    main()
