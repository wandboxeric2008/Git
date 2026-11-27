from pygls.lsp.server import LanguageServer
from lsprotocol import types

server = LanguageServer("demo-lsp", "0.0.1")


@server.feature(types.TEXT_DOCUMENT_HOVER)
def hover(params: types.HoverParams):
    doc = server.workspace.get_text_document(params.text_document.uri)
    line = doc.lines[params.position.line]
    char = params.position.character

    start = char
    while start > 0 and line[start - 1].isalnum():
        start -= 1
    end = char
    while end < len(line) and line[end].isalnum():
        end += 1
    word = line[start:end]

    tips = {
        "hello": "这是hello，你好！",
        "test": "test：测试关键词",
        "foo": "foo 示例变量",
    }

    if word in tips:
        return types.Hover(
            contents=types.MarkupContent(
                kind=types.MarkupKind.Markdown,
                value=f"**{word}**\n\n> {tips[word]}"
            )
        )
    return None


if __name__ == "__main__":
    print("LSP Server start on 127.0.0.1:8765")
    server.start_tcp("127.0.0.1", 8765)

