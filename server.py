import sys
import json
import re
from pathlib import Path
from pygls.lsp.server import LanguageServer
from lsprotocol import types

server = LanguageServer("hover-dict", "0.0.1")

word_dict = {}
dict_path = Path(".data/hovercraft.cpp.json")
try:
    with open(dict_path, "r", encoding="utf-8") as f:
        word_dict = json.load(f)
    print(f"✅ 词典加载成功，keys={list(word_dict.keys())}", file=sys.stderr)
except Exception as e:
    print(f"❌ 词典加载失败: {e}", file=sys.stderr)


@server.feature(types.INITIALIZE)
def initialize(ls: LanguageServer, params: types.InitializeParams):
    print("📨 收到 initialize 请求", file=sys.stderr)
    return types.InitializeResult(
        capabilities=types.ServerCapabilities(
            hover_provider=True
        )
    )


@server.feature(types.TEXT_DOCUMENT_HOVER)
def hover(ls: LanguageServer, params: types.HoverParams):
    doc = ls.workspace.get_text_document(params.text_document.uri)
    line = doc.lines[params.position.line]
    char = params.position.character
    m = re.search(r"[a-zA-Z0-9_]+", line[char:])
    if not m:
        return None
    w = m.group(0)
    print(f"🔍 hover 单词: {w}", file=sys.stderr)
    if w in word_dict:
        return types.Hover(
            contents=types.MarkupContent(
                kind=types.MarkupKind.Markdown,
                value=f"# 🟢【自定义词条】\n{word_dict[w]}"
            )
        )
    return None


if __name__ == "__main__":
    print("🚀 LSP 服务启动，等待 VSCode 连接...", file=sys.stderr)
    server.start_io()
import sys
import json
import re
from pathlib import Path
from pygls.server import Server
from lsprotocol.types import (
    TEXT_DOCUMENT_HOVER,
    HoverParams,
    Hover,
    MarkupContent,
    MarkupKind,
    InitializeResult,
    ServerCapabilities,
)

server = Server("hovercraft", "0.0.1")

word_dict = {}
dict_path = Path(".data/hovercraft.cpp.json")
try:
    with open(dict_path, "r", encoding="utf-8") as f:
        word_dict = json.load(f)
    print(f"✅ 词典加载成功，keys={list(word_dict.keys())}", file=sys.stderr)
except Exception as e:
    print(f"❌ 词典加载失败: {e}", file=sys.stderr)


@server.feature("initialize")
def initialize(params):
    print("📨 收到 initialize 请求", file=sys.stderr)
    return InitializeResult(
        capabilities=ServerCapabilities(
            hover_provider=True
        )
    )


@server.feature(TEXT_DOCUMENT_HOVER)
def hover(ls: Server, params: HoverParams):
    doc = ls.workspace.get_text_document(params.text_document.uri)
    line = doc.lines[params.position.line]
    char = params.position.character
    m = re.search(r"[a-zA-Z0-9_]+", line[char:])
    if not m:
        return None
    w = m.group(0)
    print(f"🔍 hover 单词: {w}", file=sys.stderr)
    if w in word_dict:
        return Hover(
            contents=MarkupContent(
                kind=MarkupKind.Markdown,
                value=f"# 🟢【自定义词条】\n{word_dict[w]}"
            )
        )
    return None


if __name__ == "__main__":
    print("🚀 LSP 服务启动，等待 VSCode 连接...", file=sys.stderr)
    server.start_io()
import sys
import json
from pathlib import Path
import re
from pygls.server import LanguageServer
from lsprotocol.types import (
    TEXT_DOCUMENT_HOVER,
    HoverParams,
    Hover,
    MarkupContent,
    MarkupKind,
    InitializeResult,
    ServerCapabilities,
)

# 实例
server = LanguageServer("hovercraft", "0.0.1")

word_dict = {}
dict_path = Path(".data/hovercraft.cpp.json")
try:
    with open(dict_path, "r", encoding="utf-8") as f:
        word_dict = json.load(f)
    print(f"✅ 词典加载成功，keys={list(word_dict.keys())}", file=sys.stderr)
except Exception as e:
    print(f"❌ 词典加载失败: {e}", file=sys.stderr)


@server.feature("initialize")
def initialize(params):
    print("📨 收到 initialize 请求", file=sys.stderr)
    return InitializeResult(
        capabilities=ServerCapabilities(
            hover_provider=True
        )
    )


@server.feature(TEXT_DOCUMENT_HOVER)
def hover(params: HoverParams):
    doc = server.workspace.get_document(params.text_document.uri)
    line = doc.lines[params.position.line]
    char = params.position.character
    m = re.search(r"[a-zA-Z0-9_]+", line[char:])
    if not m:
        return None
    w = m.group(0)
    print(f"🔍 hover 单词: {w}", file=sys.stderr)
    if w in word_dict:
        return Hover(
            contents=MarkupContent(
                kind=MarkupKind.Markdown,
                value=f"# 🟢【自定义词条】\n{word_dict[w]}"
            )
        )
    return None


if __name__ == "__main__":
    print("🚀 LSP 服务启动，等待 VSCode 连接...", file=sys.stderr)
    server.start_io()
import json
import re
from pathlib import Path
from pygls.lsp.server import LanguageServer
from lsprotocol import types

ls = LanguageServer("hovercraft", "v0.1.0")

def load_dictionary():
    workspace_root = Path.cwd()
    dict_path = workspace_root / ".data" / "hovercraft.cpp.json"
    keyword_map = {}

    if dict_path.exists():
        print(f"✅ 找到词典文件：{dict_path}")
        with open(dict_path, "r", encoding="utf-8") as f:
            data = json.load(f)
        for item in data:
            kw = item["keyword"]
            desc = item["description"]
            keyword_map[kw] = desc
        print(f"✅ 已加载关键词：{list(keyword_map.keys())}")
    else:
        print(f"❌ 词典文件不存在：{dict_path}")
    return keyword_map

keyword_dict = load_dictionary()

@ls.feature(types.TEXT_DOCUMENT_HOVER)
def hover(ls: LanguageServer, params: types.HoverParams):
    print("==== HOVER 请求触发 ====")
    uri = params.text_document.uri
    pos = params.position
    doc = ls.workspace.get_text_document(uri)
    line_text = doc.lines[pos.line]

    hover_word = None
    for m in re.finditer(r"[a-zA-Z_][a-zA-Z0-9_]*", line_text):
        if m.start() <= pos.character <= m.end():
            hover_word = m.group()
            break
    print(f"识别单词：{hover_word}")

    if hover_word and hover_word in keyword_dict:
        return types.Hover(
            contents=types.MarkupContent(
                kind=types.MarkupKind.Markdown,
                value=f"**{hover_word}**\n\n{keyword_dict[hover_word]}"
            )
        )
    return None

if __name__ == "__main__":
    ls.start_io()
